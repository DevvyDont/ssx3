#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "intersect/bxnash.h"
#include "animation/rideranimbase.h"
#include "world/instancerecord.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "fe/ferider.h"
#include "animation/animmodel.h"
#include "ai/focusbox.h"
#include "ai/dangerman.h"
#include "ai/rideranim.h"
#include "camera/trigger/cameratriggerman.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "replay/bxreplayframe.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "intersect/riderspheretree.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_cDangerMan);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
extern "C" void cDangerMan_Reset(cDangerMan* self);

struct sSlotA_101310 {
    char pad[0x18];
    unsigned int id;
    sSlotA_101310() : id(0xFFFFFFFF) {}
};

struct sSlotB_101310 {
    unsigned int id;
    char pad[0xC];
    sSlotB_101310() : id(0xFFFFFFFF) {}
};

class cTable_101310 {
public:
    void* owner;
    sSlotA_101310 a[64];
    char pad704[0x50];
    sSlotB_101310 b[64];
    cTable_101310(void* o);
};

/**
 * Constructs the AI's danger manager: stores the owning cAI, marks every slot unused and resets it.
 *
 * The member constructors set the instance ID of each of the 64 tracked elements (+0x18 of each) and of the
 * 64 danger-zone nodes to -1 before cDangerMan_Reset() runs.
 *
 * @param o  the owning cAI (On Tour pAI), whose riders cDangerMan_Update (On Tour Update) checks
 */
cTable_101310::cTable_101310(void* o)
{
    owner = o;
    ((cDangerMan*)(this))->Reset();
}
// PORT: the compiler names this ctor __13cTable_101310Pv; expose it under the address-derived name.
__asm__(".globl cDangerMan_cDangerMan\n.type cDangerMan_cDangerMan,@function\ncDangerMan_cDangerMan = __13cTable_101310Pv\n.size cDangerMan_cDangerMan,0x94\n");
#else
/**
 * Constructs the AI's danger manager: marks the 64 tracked elements and the 64 danger-zone nodes unused (instance ID
 * tResourceID::kInvalidRID), stores the owning cAI and resets it.
 *
 * The PS2 build compiles this constructor from the view above, whose member constructors store the invalid IDs.
 *
 * @param ai  the owning cAI (On Tour pAI), whose riders cDangerMan_Update (On Tour Update) checks
 */
cDangerMan::cDangerMan(cAI* ai)
{
    for (int i = 0; i < 64; i++) {
        mTrackedDangerElems[i].rID = tResourceID::kInvalidRID;
    }
    for (int i = 0; i < 64; i++) {
        mDangerZoneTrackHeap[i].rID = tResourceID::kInvalidRID;
    }
    mpAI = ai;
    Reset();
}
#endif /* RETAIL_VTABLES */
#endif

// Declared again in the block below; this first declaration gives the host the retail name.
void cDangerMan_DeleteTrackedDangerElemRecord(void*, void*) __asm__("cDangerMan_DeleteTrackedDangerElemRecord__FPvT0");

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_Update);
#ifdef SKIP_ASM
// FAKEMATCH: `do { ... } while (0)` around the recs loop (its loop notes weight self's ref, so global-alloc takes self before zoneCheckAIIndex); plain form 99.31%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.

struct sXform_13A8 {
    char pad[0x30];
    t4Vector pos;
};

class cComp_13A8 {
public:
    int f0;
    int f4;
    int f8;
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual int IsDead();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual sXform_13A8* GetXform();
};

struct sObj_13A8 {
    int pad[3];
    cComp_13A8* comp;
};

struct sBank_13A8 {
    char pad[0x1C];
    unsigned int* handles;
};

struct sWorld_13A8 {
    int pad[2];
    sBank_13A8** banks;
};


// Entry of cRider's primary vtable (_vt$6cRider, at self->mVtbl): g++ 2.95 {delta, index, pfn}.

struct sRiders_13A8 {
    char pad[0x28];
    cRider* riders[20];
    char pad78[0x78 - 0x28 - 20 * 4];
    int count;
    int getNumRiders() { return count; }
    cRider* getRider(int idx) { return riders[idx]; }
};

struct sNode_13A8 {
    unsigned int id;
    int val;
    int pad8;
    sNode_13A8* next;
};




void cDangerMan_DeleteTrackedDangerElemRecord(void*, void*);
extern "C" int cDangerMan_CalcAppliedDangerLevel(cDangerMan*, int);

static inline sObj_13A8* toPtr_13A8(unsigned int v)
{
    return (sObj_13A8*)(v << 2); // PORT: packed pointer in a 32-bit handle
}

static inline sObj_13A8* lookup_13A8(unsigned int id)
{
    sBank_13A8* b = ((sWorld_13A8*)cWorld_m_pTheWorld->m_pWorldCache)->banks[id & 0xFF];
    if (b) {
        unsigned int v = WC_TAG_LOC(b->handles[id >> 8]);
        if (v)
            return toPtr_13A8(v);
    }
    return 0;
}

static inline tInstanceRecord* GetInstanceResource(unsigned int id); // defined with cDangerMan_AddDangerElem

/**
 * Updates the danger tracking: one rider's danger zones, the per-rider countdowns and the tracked danger elements.
 *
 * When danger zones exist (list +0xB58), tests the rider whose index is at +0xB5C (0 past the rider count) against each
 * zone's instance (the rider's virtual isIntersecting). The highest zone level found goes into that rider's record
 * (+0x70C, 12 bytes per rider) with a 60-tick countdown, then the record's applied level is recomputed
 * (cDangerMan_CalcAppliedDangerLevel). Each of the 6 records with a level counts down and is cleared at 0. Then each
 * used element of the 64 tracked ones (+4, 0x1C bytes, keDangerElemState_Dead = free): while dying its delay (+4) drops
 * by 1/60 and it is deleted (cDangerMan_DeleteTrackedDangerElemRecord) at 0; when its instance is gone or dead it
 * starts dying (keDangerElemState_Dying), otherwise its position is copied from the instance. It ends with an empty
 * loop over the riders. cAI_update calls it.
 */
// cDangerMan::Update(void) (SSX On Tour symbols; riders are cAI::getRider/getNumRiders, the zone lookup is
// cWorld::getTheWorld()->getInstanceResource(id)).
extern "C" void cDangerMan_Update(cDangerMan* self)
{
    if (((sNode_13A8*)self->mpActiveList)) {
        int zoneCheckAIIndex = self->mRiderIndexDangerZoneCheck;
#if RETAIL_VTABLES
        if (!(zoneCheckAIIndex < ((sRiders_13A8*)self->mpAI)->getNumRiders()))
            zoneCheckAIIndex = 0;
        cRider* pRider = ((sRiders_13A8*)self->mpAI)->getRider(zoneCheckAIIndex);
#else
        if (!(zoneCheckAIIndex < self->mpAI->NumberOfRidersAllocated))
            zoneCheckAIIndex = 0;
        cRider* pRider = self->mpAI->Riders[zoneCheckAIIndex];
#endif /* RETAIL_VTABLES */
        char* sub = (char*)&VPTR_AT(pRider, sizeof(cRiderState));
        tRiderDangerTrack* pCurrentRiderTrack = &((&self->mRiderDangerTrack[0]))[zoneCheckAIIndex];
        sNode_13A8* pCurrDangerZone = ((sNode_13A8*)self->mpActiveList);
        int baseDangerZoneLevel = 0;
        do {
#if RETAIL_VTABLES
            sVEntry<int(void*, sObj_13A8*)>* vt = *(sVEntry<int(void*, sObj_13A8*)>**)&VPTR_AT(pRider, sizeof(cRiderState));
            int (**pf)(void*, sObj_13A8*) = &vt[kRiderVt_isIntersecting].fn;
            if ((*pf)(vthis(sub, vt[kRiderVt_isIntersecting]), lookup_13A8(pCurrDangerZone->id))) {
#else
            if (pRider->isIntersecting(GetInstanceResource(pCurrDangerZone->id))) {
#endif /* RETAIL_VTABLES */
                if (baseDangerZoneLevel < pCurrDangerZone->val)
                    baseDangerZoneLevel = pCurrDangerZone->val;
            }
            pCurrDangerZone = pCurrDangerZone->next;
        } while (pCurrDangerZone);
        if (baseDangerZoneLevel) {
            pCurrentRiderTrack->baseLevel = baseDangerZoneLevel;
            pCurrentRiderTrack->expiryTicksLeft = 60;
        }
        pCurrentRiderTrack->appliedLevel = cDangerMan_CalcAppliedDangerLevel(self, zoneCheckAIIndex);
    }
    do { // FAKEMATCH: see header
    for (int i = 0; i < 6; i++) {
        tRiderDangerTrack* riderTrack = &((&self->mRiderDangerTrack[0]))[i];
        if (riderTrack->baseLevel) {
            if (--riderTrack->expiryTicksLeft == 0) {
                riderTrack->baseLevel = 0;
                riderTrack->appliedLevel = 0;
            }
        }
    }
    } while (0);
    if (self->mTrackedDangerElemNum) {
        int numTrackedProcessed = self->mTrackedDangerElemNum;
        for (int currElem = 0; currElem < 64; currElem++) {
            if (!numTrackedProcessed)
                break;
            tDangerElemInfo* pCurrElem = &((&self->mTrackedDangerElems[0]))[currElem];
            if (pCurrElem->state == cDangerMan::keDangerElemState_Dead)
                continue;
            numTrackedProcessed--;
            if (pCurrElem->state == cDangerMan::keDangerElemState_Dying) {
                pCurrElem->endDelaySecsLeft -= 0.01666666753590107f;
                if (pCurrElem->endDelaySecsLeft <= 0.0f) {
                    cDangerMan_DeleteTrackedDangerElemRecord(self, pCurrElem);
                    continue;
                }
            }
#if RETAIL_VTABLES
            cComp_13A8* pInstNode = lookup_13A8(pCurrElem->rID)->comp;
            if (pInstNode == 0 || pInstNode->IsDead()) {
#else
            cInstanceNode* pInstNode = GetInstanceResource(pCurrElem->rID)->m_pActiveNode;
            if (pInstNode == 0 || pInstNode->isComplete()) {
#endif /* RETAIL_VTABLES */
                pCurrElem->state = cDangerMan::keDangerElemState_Dying;
            } else {
#if RETAIL_VTABLES
                t4Vector instPos = pInstNode->GetXform()->pos;
#else
                t4Vector instPos = pInstNode->getRootTransform()->row[3];
#endif /* RETAIL_VTABLES */
                pCurrElem->pos[0] = instPos.x;
                pCurrElem->pos[1] = instPos.y;
                pCurrElem->pos[2] = instPos.z;
            }
        }
    }
#if RETAIL_VTABLES
    for (int i = 0; i < ((sRiders_13A8*)self->mpAI)->count; i++) {
#else
    for (int i = 0; i < self->mpAI->NumberOfRidersAllocated; i++) {
#endif /* RETAIL_VTABLES */
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_Reset);
#ifdef SKIP_ASM
/**
 * Empties the danger manager: frees every tracked element and danger zone and clears the riders' danger
 * levels.
 *
 * Sets the tracked count to 0 and all 64 element states to 2 (free), clears the danger level and the
 * cDangerMan_CalcAppliedDangerLevel value of each of the 6 rider records, chains the 64 zone nodes into the free list,
 * empties the active zone list, sets the zone-check rider index to 0 and clears the active avalanche count.
 */
void cDangerMan::Reset()
{
    int i;
    mTrackedDangerElemNum = 0;
    int j;
    for (j = 0; j < 64; j++)
        mTrackedDangerElems[j].state = 2;
    for (i = 0; i < 6; i++) {
        mRiderDangerTrack[i].baseLevel = 0;
        mRiderDangerTrack[i].appliedLevel = 0;
    }
    for (i = 0; i < 63; i++)
        mDangerZoneTrackHeap[i].pNext = &mDangerZoneTrackHeap[i + 1];
    mpInactiveList = mDangerZoneTrackHeap;
    mDangerZoneTrackHeap[63].pNext = 0;
    mpActiveList = 0;
    mRiderIndexDangerZoneCheck = 0;
    mNumActiveAvalanche = 0;
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_AddDangerElem);
#ifdef SKIP_ASM
extern "C" void cDangerMan_RemoveDangerElem(cDangerMan*, unsigned int*);

// The world instance with resource id @p id (On Tour cWorld::getInstanceResource, inlined): the instance table (cache
// type 3) of the section in the id's low byte holds the record's address / 4 at index id >> 8; 0 when not loaded.
static inline tInstanceRecord* GetInstanceResource(unsigned int id)
{
    cWorldCacheTable* section = cWorld_m_pTheWorld->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (section) {
        unsigned int memLoc = section->m_pCacheTable[3].m_pDataTag[id >> 8].m_bfuiMemLoc;
        if (memLoc)
            return (tInstanceRecord*)(memLoc << 2); // PORT: packed pointer in a 32-bit handle
    }
    return 0;
}

/**
 * Starts tracking a world instance as a danger element.
 *
 * Does nothing when the instance (looked up by id in the world cache) is missing or dead. Otherwise drops any element
 * with the same id (cDangerMan_RemoveDangerElem), takes the first free element (keDangerElemState_Dead) of the 64 and
 * fills it: keDangerElemState_Active, the id,
 * @p x and @p y, and the instance's position; the element count +0x704 goes up. Nothing happens when all are in use.
 * DangerStartFunc calls it.
 *
 * @param idp  the instance id
 * @param x  stored in the element's first word
 * @param y  how long, in seconds, the element stays after its instance is gone (cDangerMan_Update counts it down)
 */
void cDangerMan::AddDangerElem(unsigned int* idp, float x, float y)
{
    cInstanceNode* instNode = GetInstanceResource(*idp)->m_pActiveNode;
    if (instNode == 0)
        return;
    if (instNode->isComplete())
        return;
    RemoveDangerElem(idp);
    for (int i = 0; i < 64; i++) {
        tDangerElemInfo* elemInfo = &((&mTrackedDangerElems[0]))[i];
        if (elemInfo->state == keDangerElemState_Dead) {
            elemInfo->state = keDangerElemState_Active;
            elemInfo->rID = *idp;
            elemInfo->radius = x;
            elemInfo->endDelaySecsLeft = y;
            t4Vector instPos = instNode->getRootTransform()->row[3];
            elemInfo->pos[0] = instPos.x;
            elemInfo->pos[1] = instPos.y;
            elemInfo->pos[2] = instPos.z;
            mTrackedDangerElemNum++;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_RemoveDangerElem);
#ifdef SKIP_ASM
void cDangerMan_DeleteTrackedDangerElemRecord(void*, void*);

/**
 * Stops tracking the danger element of an instance.
 *
 * Walks the used elements of the 64 and deletes the first one with the id (cDangerMan_DeleteTrackedDangerElemRecord).
 * cDangerMan_AddDangerElem and DangerEndFunc call it.
 *
 * @param idp  the instance id
 */
void cDangerMan::RemoveDangerElem(unsigned int* idp)
{
    int n = mTrackedDangerElemNum;
    if (n != 0) {
        int remaining = n;
        for (int i = 0; i < 64 && remaining != 0; i++) {
            tDangerElemInfo* elemInfo = &((&mTrackedDangerElems[0]))[i];
            if (elemInfo->state != keDangerElemState_Dead) {
                remaining--;
                if (elemInfo->rID == *idp) {
                    DeleteTrackedDangerElemRecord(elemInfo);
                    return;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_AddDangerVolume);
#ifdef SKIP_ASM
struct P_1900 { char pad[0xB54]; tDangerZoneTrack *freelist; tDangerZoneTrack *used; };

/**
 * Adds a danger zone for an instance, or one more reference to it.
 *
 * When the zone list (+0xB58) already holds the id, its reference count goes up. Otherwise a node is taken from the
 * free list (+0xB54; there is no check for an empty list) and put at the front of the zone list with the id, @p level
 * and one reference. cDangerMan_Update tests riders against these zones. EnableDangerZoneFunc calls it.
 *
 * @param instId  the zone's instance id
 * @param level  the zone's danger level
 */
void cDangerMan::AddDangerVolume(int *instId, int level)
{
    tDangerZoneTrack *currActiveZone;
    tDangerZoneTrack *n;

    for (currActiveZone = mpActiveList; currActiveZone != 0; currActiveZone = currActiveZone->pNext) {
        if (((int)currActiveZone->rID) == *instId) {
            currActiveZone->refCount++;
            return;
        }
    }
    n = mpInactiveList;
    mpInactiveList = (tDangerZoneTrack*)n->pNext;
    n->rID = *instId;
    n->level = level;
    n->refCount = 1;
    n->pNext = mpActiveList;
    mpActiveList = (tDangerZoneTrack*)n;
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_RemoveDangerVolume);
#ifdef SKIP_ASM
/**
 * Drops one reference to an instance's danger zone, and frees the zone at zero.
 *
 * The freed node goes back to the free list (mpInactiveList). When no zone is left, the zone level and applied level
 * of all 6 rider records are cleared. DisableDangerZoneFunc calls it.
 *
 * @param key  the zone's instance id
 */
void cDangerMan::RemoveDangerVolume(int* key)
{
    tDangerZoneTrack* prev = 0;
    tDangerZoneTrack* n = mpActiveList;
    while (n) {
        if (((int)n->rID) == *key) {
            if (--n->refCount == 0) {
                if (prev) prev->pNext = n->pNext;
                else mpActiveList = n->pNext;
                n->pNext = mpInactiveList;
                mpInactiveList = n;
                if (mpActiveList == 0) {
                    for (int k = 0; k < 6; k++) {
                        mRiderDangerTrack[k].baseLevel = 0;
                        mRiderDangerTrack[k].appliedLevel = 0;
                    }
                }
            }
            return;
        }
        prev = n;
        n = n->pNext;
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", cDangerMan_GetRiderDangerLevel);
#ifdef SKIP_ASM
/**
 * Returns a rider's applied danger level (the second word of its 12-byte record at +0x70C, set by cDangerMan_Update).
 *
 * cRider_updateDangerLevel calls it with the rider's mAIIndex.
 *
 * @param aiIndex  the rider's index
 * @return the applied danger level
 */
int cDangerMan::GetRiderDangerLevel(int aiIndex)
{
    return mRiderDangerTrack[aiIndex].appliedLevel;
}
#endif
