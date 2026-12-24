#include "vtable.h"
#include "common.h"
#include "eefpu.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "bx/math3d.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "object/debouncenode.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "replay/bxreplayframe.h"
#include "main/crowdman3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "object/effectmodifier.h"

//100%
INCLUDE_ASM("object/crowdman3d", __11cCrowdMan3d);
#ifdef SKIP_ASM
/**
 * Constructs the 3D crowd manager: five crowd blocks of 0x1F4 bytes, all empty.
 *
 * For each block it sets the crowd model id (+0x4) and all 32 member ids (+0xC, 8-byte entries) to -1 and resets the
 * block with tCrowdBlock3d_reset, stores the manager in TheCrowdMan3d (the global the world scripts and replay code use), then
 * resets all five blocks again. cGame's loader allocates it (2500 bytes, "CrowdMan3d").
 */
cCrowdMan3d::cCrowdMan3d()
{
    tCrowdBlock3d* crowdBlock = mBlocks;
    int i;
    for (i = 4; i != -1; i--) {
        tCrowdBlock3d* next = crowdBlock + 1;
        crowdBlock->mModelId = tCrowdBlock3d::kFree;
        tCrowdMember3d* memberSlot = crowdBlock->mMembers;
        int j;
        for (j = 31; j != -1; j--) {
            memberSlot->mInstanceId = tCrowdBlock3d::kFree;
            memberSlot++;
        }
        crowdBlock->reset();
        crowdBlock = next;
    }
    TheCrowdMan3d = this;
    for (i = 0; i < 5; i++) {
        mBlocks[i].reset();
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", _$_11cCrowdMan3d);
#ifdef SKIP_ASM
extern int TheCrowdMan3d_view __asm__("TheCrowdMan3d");

/**
 * Destroys the 3D crowd manager.
 *
 * Frees each block's animation data (tCrowdBlock3d_destroy), clears the global TheCrowdMan3d, then runs the block destructor
 * (tCrowdBlock3d_destroy again) over the five blocks in reverse and deletes the manager when bit 0 of flags is set. The second
 * pass is harmless because tCrowdBlock3d_freeAnimation nulls the pointers it frees.
 */
cCrowdMan3d::~cCrowdMan3d()
{
    int i;
    for (i = 0; i < 5; i++) {
        mBlocks[i].destroy();
    }
    TheCrowdMan3d_view = 0;
    if (mBlocks != 0) {
        tCrowdBlock3d* blockIter = mBlocks + 5;
        while (mBlocks != blockIter) {
            blockIter--;
            blockIter->destroy();
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_clearAllBlocks);
#ifdef SKIP_ASM
/**
 * Empties every crowd block of the 3D crowd manager.
 *
 * For each of the five blocks: frees its animation data (tCrowdBlock3d_destroy) and resets its state (tCrowdBlock3d_reset). Used
 * before a replay frame is read (cCrowdMan3d_readFromReplayFrame).
 */
void cCrowdMan3d::clearAllBlocks()
{
    int i;
    for (i = 0; i < 5; i++) {
        mBlocks[i].destroy();
        mBlocks[i].reset();
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_removeSectionMembers);
#ifdef SKIP_ASM
/**
 * Removes every crowd member that belongs to a world section from all five crowd blocks.
 *
 * Calls func_00344898 on each block; that drops the members whose instance id has the section in its low byte and frees
 * a block that becomes empty. cGame_sectionUnloading calls it with the unloading section.
 *
 * @param sectionId  world section id being unloaded
 */
void cCrowdMan3d::removeSectionMembers(void* sectionId)
{
    int i;
    for (i = 0; i < 5; i++) {
        func_00344898(&mBlocks[i], sectionId);
    }
}
#endif

INCLUDE_ASM("object/crowdman3d", func_00343C60);

//100%
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_removeMember);
#ifdef SKIP_ASM
// FAKEMATCH: a dead two-variable cycle `dA = dB + id; dB = dA;` (dB = 0 before the loop) on release()'s not-found path, so
// `id` is still referenced after the found arm when cse2 picks the canonical register for `ents[j].ref.id == id` (flow
// deletes the cycle); plain form 92.09% (the earlier `id == ents[j].ref.id` spelling scores 96.46%). Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" cWorld* cObjectInterface_getWorld();
struct sDebounceState;
extern "C" void tCrowdBlock3d_reset(sDebounceState* self);
extern "C" void* tCrowdBlock3d_freeAnimation(void* self);


static inline tInstanceRecord* refToPtr3F38(unsigned int p)
{
    return (tInstanceRecord*)(p << 2);
}

struct sModelSet3F38 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C

    tInstanceRecord* lookup(unsigned int idx)
    {
        unsigned int p = WC_TAG_LOC(refs[idx]);
        if (p == 0) {
            return 0;
        }
        return refToPtr3F38(p);
    }
};

struct sWorld3F38 {
    char pad_0x0[0x8];
    sModelSet3F38** sets;   // 0x8
};

static inline tInstanceRecord* getModel3F38(unsigned int id)
{
    sModelSet3F38* set = (*(sWorld3F38**)cObjectInterface_getWorld())->sets[id & 0xFF];
    if (set == 0) {
        return 0;
    }
    return set->lookup(id >> 8);
}

struct sModelRef3F38 {
    unsigned int id;

    tInstanceRecord* get()
    {
        return getModel3F38(id);
    }
};

struct sEnt3F38 {
    sModelRef3F38 ref;
    int f4;
};

struct sBlock3F38 {
    int count;              // 0x0
    int f4;                 // 0x4
    unsigned int key;       // 0x8
    sEnt3F38 ents[32];      // 0xC
    char pad[0x1F4 - 0x10C];

    void release(unsigned int id)
    {
        unsigned int dA;
        unsigned int dB = 0;
        for (int j = 0; j < 32; j++) {
            if (ents[j].ref.id == id) {
                sEnt3F38* e = &ents[j];
                tInstanceRecord* m2 = e->ref.get();
                m2->m_iFlags = (((unsigned int)m2->m_iFlags) & 0xFFFFFFFB) | 2;
                ents[j].ref.id = 0xFFFFFFFF;
                if (--count <= 0) {
                    tCrowdBlock3d_freeAnimation(this);
                    tCrowdBlock3d_reset((sDebounceState*)this);
                }
                return;
            }
            dA = dB + id;
            dB = dA;
        }
    }
};

struct sDebounceMgr3F38 {
    sBlock3F38 blocks[5];
};

/**
 * Removes one instance from the 3D crowd it belongs to.
 *
 * Looks up the instance record for id, takes the crowd key from its model (+0x80, value >> 8) and finds the block whose
 * key (+0x8) matches. In that block it clears the member entry with this id, sets the record's flags to (flags & ~0x4)
 * | 0x2, decrements the member count (+0x0) and, when the block is empty, frees its animation data (tCrowdBlock3d_freeAnimation) and
 * resets it (tCrowdBlock3d_reset). The world script handler calls it for crowd command 1.
 *
 * @param id  instance id (tResourceID) of the crowd member
 */
extern "C" void cCrowdMan3d_removeMember(sDebounceMgr3F38* self, unsigned int id)
{
    tInstanceRecord* model = getModel3F38(id);
    unsigned int* key = ((unsigned int*)model->m_Model);
    for (int i = 0; i < 5; i++) {
        if (*key >> 8 == self->blocks[i].key) {
            self->blocks[i].release(id);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_update);
#ifdef SKIP_ASM
/**
 * Updates the 3D crowds: advances the animation of every block that is in use.
 *
 * A block is in use while its key (+0x8) is not tCrowdBlock3d::kFree; each such block goes through tCrowdBlock3d_updateAnimation.
 * Called once per game update for cGame's CrowdMan3d.
 */
void cCrowdMan3d::update()
{
    int i;
    tCrowdBlock3d* crowdBlock = mBlocks;
    for (i = 0; i < 5; i++) {
        if (mBlocks[i].mKey != tCrowdBlock3d::kFree) {
            tCrowdBlock3d_updateAnimation(crowdBlock);
        }
        crowdBlock++;
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_render);
#ifdef SKIP_ASM
extern "C" void tCrowdBlock3d_render(void* elem);

/**
 * Renders the 3D crowds: draws every block that is in use.
 *
 * A block is in use while its key (+0x8) is not tCrowdBlock3d::kFree; each such block is drawn by tCrowdBlock3d_render. Called
 * from the game render pass.
 */
void cCrowdMan3d::render()
{
    int i;
    tCrowdBlock3d* crowdBlock = mBlocks;
    for (i = 0; i < 5; i++) {
        if (mBlocks[i].mKey != tCrowdBlock3d::kFree) {
            crowdBlock->render();
        }
        crowdBlock++;
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_writeToReplayFrame);
#ifdef SKIP_ASM
class cDebounceStream;
extern "C" void tCrowdBlock3d_writeToReplayFrame(void* self, cBxReplayFrame* s);



/**
 * Writes the 3D crowd manager to a replay frame.
 *
 * For each of the five blocks it writes the 4-byte key (+0x8) through the stream's write slot (vtable entry 1) and, for
 * a block in use, the block's member data (tCrowdBlock3d_writeToReplayFrame).
 *
 * @param replayStream  replay stream to write to
 */
void cCrowdMan3d::writeToReplayFrame(cBxReplayFrame* replayStream)
{
    int i;
    for (i = 0; i < 5; i++) {
        replayStream->write((const char*)&mBlocks[i].mKey, 4);
        if (mBlocks[i].mKey != tCrowdBlock3d::kFree) {
            mBlocks[i].writeToReplayFrame(replayStream);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/crowdman3d", cCrowdMan3d_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void tCrowdBlock3d_readFromReplayFrame(void* self, cBxReplayFrame* s);



/**
 * Reads the 3D crowd manager back from a replay frame.
 *
 * Empties all blocks first (cCrowdMan3d_clearAllBlocks), then for each of the five reads the 4-byte key (+0x8) through the stream's
 * read slot (vtable entry 2) and, for a block in use, its member data and animation (tCrowdBlock3d_readFromReplayFrame).
 *
 * @param replayStream  replay stream to read from
 */
void cCrowdMan3d::readFromReplayFrame(cBxReplayFrame* replayStream)
{
    int i;
    clearAllBlocks();
    for (i = 0; i < 5; i++) {
        replayStream->read((char*)&mBlocks[i].mKey, 4);
        if (mBlocks[i].mKey != tCrowdBlock3d::kFree) {
            mBlocks[i].readFromReplayFrame(replayStream);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_reset);
#ifdef SKIP_ASM
/**
 * Resets one crowd block to empty.
 *
 * Zeroes mNumMembers, mAnimTime, the animation pointers (mpAnimMats, mpMeshAnims, mpModel), mFirstMaterialKind and
 * mNumMaterials; sets mModelId and mKey to kFree and every member entry (32 of them) to id kFree, value 0. It does not
 * free anything.
 */
void tCrowdBlock3d::reset()
{
    int i;
    mNumMembers = 0;
    mAnimTime = 0.0f;
    mKey = kFree;
    mModelId = kFree;
    mpAnimMats = 0;
    mpMeshAnims = 0;
    mpModel = 0;
    mFirstMaterialKind = 0;
    mNumMaterials = 0;
    for (i = 0; i < 32; i++) {
        mMembers[i].mInstanceId = kFree;
        mMembers[i].mValue = 0;
    }
}
#endif


//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_destroy__FPv);
#ifdef SKIP_ASM
/**
 * Destroys one crowd block by freeing its animation data (tCrowdBlock3d_freeAnimation).
 */
void tCrowdBlock3d::destroy()
{
    tCrowdBlock3d_freeAnimation(this);
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_setModel);
#ifdef SKIP_ASM
extern "C" void tCrowdBlock3d_buildAnimation(void* self);

/**
 * Sets the crowd model of a block and builds its animation data.
 *
 * Stores modelId at +0x4, zeroes the animation time (+0x1DC), sets the time step (+0x1E4) to 1 / the frame rate at
 * cAppMan_TheAppMan +0x10 and calls tCrowdBlock3d_buildAnimation.
 *
 * @param modelId  instance id (tResourceID) of the crowd model
 */
void tCrowdBlock3d::setModel(int modelId)
{
    char* owner = (char*)this;
    cAppMan* appMan = cAppMan_TheAppMan;
    *(int*)(owner + 0x4) = modelId;
    *(int*)(owner + 0x1DC) = 0;
    *(float*)(owner + 0x1E4) = 1.0f / (float)appMan->TimerHz;
    tCrowdBlock3d_buildAnimation(this);
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_buildAnimation);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern "C" void MEM_fill(void* p, int v, int n);

struct sDbPad_43A8 {
    char data[0x40];
    sDbPad_43A8() {}
};



struct sDbItem_43A8 {
    char pad_0x0[0xC];
    int fC;                         // 0xC
    char* data;                     // 0x10
};

struct sDbList_43A8 {
    int count;                      // 0x0
    sDbItem_43A8* items[1];         // 0x4
};


struct sDbSlot_43A8 {
    unsigned short value;           // 0x0
    short ids[3];                   // 0x2
    int f8;
    int fC;
    int f10;
};

static inline tInstanceRecord* refToPtr_43A8(unsigned int p)
{
    return (tInstanceRecord*)(p << 2);
}

struct sDbModelSet_43A8 {
    char pad_0x0[0x1C];
    unsigned int* refs;             // 0x1C

    tInstanceRecord* lookup(unsigned int idx)
    {
        unsigned int p = WC_TAG_LOC(refs[idx]);
        if (p == 0) {
            return 0;
        }
        return refToPtr_43A8(p);
    }
};

struct sDbWorld_43A8 {
    char pad_0x0[0x8];
    sDbModelSet_43A8** sets;        // 0x8
};

struct sDbModelRef_43A8 {
    unsigned int id;

    tInstanceRecord* get()
    {
        sDbModelSet_43A8* set = (*(sDbWorld_43A8**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return set->lookup(id >> 8);
    }
};

struct sDbOwner_43A8 {
    int field_0x0;
    sDbModelRef_43A8 model;         // 0x4
    char pad_0x8[0x104];
    int nActive;                    // 0x10C
    int count;                      // 0x110
    int first;                      // 0x114
    int total;                      // 0x118
    sDbSlot_43A8* ptrs[8];          // 0x11C
    sDbSlot_43A8 slots[8];          // 0x13C
    float time;                     // 0x1DC
    float period;                   // 0x1E0
    float step;                     // 0x1E4
    sDbPad_43A8* buf;               // 0x1E8
    cMeshAnimFrame* meshes;         // 0x1EC
    tModelRecord* def;               // 0x1F0
};

extern "C" void tCrowdBlock3d_buildPartMatrices_43A8(void* self) __asm__("tCrowdBlock3d_buildPartMatrices");



extern "C" void tCrowdBlock3d_buildAnimation_impl(sDbOwner_43A8* self) __asm__("tCrowdBlock3d_buildAnimation");
/**
 * Builds a crowd block's animation data from its crowd model.
 *
 * Looks up the model record (id at +0x4) and takes its anim def (+0x80) and the period (def +0x14). Allocates one
 * 64-byte matrix per def entry ("AnimMats", +0x1E8), counts the entries with an animation source (+0x10C) and allocates
 * that many cMeshAnimFrame objects ("CrowdAnimMesh", 0xD0 bytes each, +0x1EC), initialising each from its source
 * (cAnimFrame_setAnimRecord) and updating it to the current time (vtable entry 2). Builds the part matrices (tCrowdBlock3d_buildPartMatrices), then
 * reads the model's item list (+0x94): +0x114 takes the first word of the first item with data, +0x110 the item count,
 * and for each item the slot pointer table (+0x11C) points at its own 20-byte slot (+0x13C, with the item's +0xC and
 * the u16 at data +0x4) or at the item itself when it has no data.
 *
 * Likely bug: the loop that sets the slot's three ids to -1 always writes slot 0, not the current slot. The tables hold
 * 8 entries but the item count is not checked against that.
 */
extern "C" void tCrowdBlock3d_buildAnimation_impl(sDbOwner_43A8* self)
{
    tInstanceRecord* animModel = self->model.get();
    int i;
    self->def = animModel->m_Model;
    self->period = self->def->m_fAnimTime;
    sDbPad_43A8*& buf = self->buf;
    buf = new ("AnimMats", 0x20000000, 0) sDbPad_43A8[self->def->m_iNumMeshes];
    tMeshHeirarchyRecord* entry = self->def->m_MeshHeirarchy;
    self->nActive = 0;
    for (i = 0; i < self->def->m_iNumMeshes; i++, entry++) {
        if (((void*)entry->m_MeshAnim) != 0)
            self->nActive++;
    }
    if (self->nActive != 0) {
        cMeshAnimFrame*& meshes = self->meshes;
        meshes = new ("CrowdAnimMesh", 0x20000000, 0) cMeshAnimFrame[self->nActive];
    } else {
        self->meshes = 0;
    }
    entry = self->def->m_MeshHeirarchy;
    int k = 0;
    for (i = 0; i < self->def->m_iNumMeshes; i++, entry++) {
        if (((void*)entry->m_MeshAnim) != 0) {
            self->meshes[k++].setAnimRecord((float*)entry->m_MeshAnim);
        }
    }
    for (i = 0; i < self->nActive; i++) {
#if RETAIL_VTABLES
        // the offset first (i * 0xD0), as retail adds it; &meshes[i] adds the base first
        cMeshAnimFrame* frame = (cMeshAnimFrame*)(i * 0xD0 + (int)self->meshes);
#else
        cMeshAnimFrame* frame = &self->meshes[i];
#endif /* RETAIL_VTABLES */
        frame->update(self->time);
    }
    tCrowdBlock3d_buildPartMatrices_43A8(self);
    self->first = 0;
    self->count = ((sDbList_43A8*)animModel->m_MaterialBlock)->count;
    for (i = 0; i < self->count; i++) {
        char* itemData = ((sDbList_43A8*)animModel->m_MaterialBlock)->items[i]->data;
        if (itemData != 0) {
            self->first = *(int*)itemData;
            break;
        }
    }
    MEM_fill(&self->total, 0, 196);
    self->total = self->count;
    for (i = 0; i < self->count; i++) {
        sDbItem_43A8* item = ((sDbList_43A8*)animModel->m_MaterialBlock)->items[i];
        if (item->data != 0) {
            self->ptrs[i] = &self->slots[i];
            self->ptrs[i]->fC = item->fC;
            short* slotIds = (short*)self->slots;
            for (int j = 1; j < 4; j++) {
                slotIds[j] = -1;
            }
            self->slots[i].value = *(unsigned short*)(item->data + 4);
        } else {
            self->ptrs[i] = (sDbSlot_43A8*)item;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_selectVariant);
#ifdef SKIP_ASM
struct sItem4730 {
    char pad_0x0[0x10];
    char* data;             // 0x10
};

struct sItemList4730 {
    int count;              // 0x0
    sItem4730* items[1];    // 0x4
};


static inline tInstanceRecord* refToPtr4730(unsigned int p)
{
    return (tInstanceRecord*)(p << 2);
}

struct sModelSet4730 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C

    tInstanceRecord* lookup(unsigned int idx)
    {
        unsigned int p = WC_TAG_LOC(refs[idx]);
        if (p == 0) {
            return 0;
        }
        return refToPtr4730(p);
    }
};

struct sWorld4730 {
    char pad_0x0[0x8];
    sModelSet4730** sets;   // 0x8
};


struct sModelRef4730 {
    unsigned int id;

    tInstanceRecord* get()
    {
        sModelSet4730* set = (*(sWorld4730**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return set->lookup(id >> 8);
    }
};

struct sSlot4730 {
    unsigned short value;   // 0x0
    char pad_0x2[0x12];
};

struct sDebounce4730 {
    int field_0x0;
    sModelRef4730 model;    // 0x4
    char pad_0x8[0x108];
    int count;              // 0x110
    char pad_0x114[0x28];
    sSlot4730 slots[1];     // 0x13C
};

/**
 * Selects the per-item value for one crowd member variant.
 *
 * For every item of the block's crowd model (+0x94 list) that has data, copies the u16 at data + 4 + index * 4 into
 * that item's slot value (+0x13C + 20 * item).
 *
 * @param index  variant index (the member entry's value)
 */
extern "C" void tCrowdBlock3d_selectVariant(sDebounce4730* self, int index)
{
    tInstanceRecord* animModel = self->model.get();
    for (int i = 0; i < self->count; i++) {
        char* itemData = ((sItemList4730*)animModel->m_MaterialBlock)->items[i]->data;
        if (itemData != 0) {
            self->slots[i].value = *(unsigned short*)(itemData + (index << 2) + 4);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_freeAnimation);
#ifdef SKIP_ASM
struct sDebounceOwner4800 {
    char pad_0x0[0x1E8];
    void* buf;                  // 0x1E8
    cMeshAnimFrame* items;   // 0x1EC, array-new block (count at -0x10)
};

// The unit declares tCrowdBlock3d_freeAnimation as `void* (void*)`, but the body returns nothing
// (its wrapper tCrowdBlock3d_destroy only forwards). Bound by asm label.
void tCrowdBlock3d_freeAnimation_v(sDebounceOwner4800* self) __asm__("tCrowdBlock3d_freeAnimation");

/**
 * Frees a crowd block's animation data.
 *
 * Destroys the cMeshAnimFrame array (+0x1EC; each element's destructor, vtable entry 1, in reverse, then frees the
 * array block) and frees the matrix buffer (+0x1E8); both pointers end up null.
 */
void tCrowdBlock3d_freeAnimation_v(sDebounceOwner4800* self)
{
    delete[] self->items;
    if (self->buf != 0) {
        cMemMan_free(self->buf);
    }
    self->items = 0;
    self->buf = 0;
}
#endif

INCLUDE_ASM("object/crowdman3d", func_00344898);

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_updateAnimation);
#ifdef SKIP_ASM
struct sDebounceOwner49F0 {
    char pad_0x0[0x10C];
    int count;                  // 0x10C
    char pad_0x110[0xCC];
    float time;                 // 0x1DC
    float period;               // 0x1E0
    float step;                 // 0x1E4
    void* buf;                  // 0x1E8
    cMeshAnimFrame* items;   // 0x1EC
};

extern "C" void tCrowdBlock3d_buildPartMatrices(sDebounceOwner49F0* self);

/**
 * Advances a crowd block's animation by one frame.
 *
 * Adds the time step (+0x1E4) to the time (+0x1DC), wrapping it by the period (+0x1E0), updates each animated mesh
 * (+0x1EC, count +0x10C) to the new time through its vtable entry 2 and rebuilds the part matrices (tCrowdBlock3d_buildPartMatrices).
 *
 * @param elem  the crowd block (0x1F4 bytes)
 */
extern "C" void tCrowdBlock3d_updateAnimation(void* elem)
{
    sDebounceOwner49F0* self = (sDebounceOwner49F0*)elem;
    float newTime = self->time + self->step;
    self->time = newTime;
    if (newTime > self->period) {
        self->time = newTime - self->period;
    }
    for (int i = 0; i < self->count; i++) {
        self->items[i].update(self->time);
    }
    tCrowdBlock3d_buildPartMatrices(self);
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_buildPartMatrices);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


struct sDbMat_4AA0 {
    t4Vector r[4];
};

struct sDbPart_4AA0 {
    int parent;             // 0x0
    int pad4;
    int animated;           // 0x8
    sDbMat_4AA0* mat;       // 0xC
};

struct sDbModelInfo_4AA0 {
    int pad0;
    int count;              // 0x4
    sDbPart_4AA0* parts;    // 0x8
};

struct sDbInst_4AA0 {
    char pad_0x00[0x84];
    float scale;            // 0x84
};

static inline sDbInst_4AA0* refToPtr_4AA0(unsigned int p)
{
    return (sDbInst_4AA0*)(p << 2);
}

struct sDbModelSet_4AA0 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C

    sDbInst_4AA0* lookup(unsigned int idx)
    {
        unsigned int p = WC_TAG_LOC(refs[idx]);
        if (p == 0) {
            return 0;
        }
        return refToPtr_4AA0(p);
    }
};

struct sDbWorld_4AA0 {
    char pad_0x0[0x8];
    sDbModelSet_4AA0** sets;    // 0x8
};

struct sDbModelRef_4AA0 {
    unsigned int id;

    sDbInst_4AA0* get()
    {
        sDbModelSet_4AA0* set = (*(sDbWorld_4AA0**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return set->lookup(id >> 8);
    }
};

struct sDbItem_4AA0 {
    char pad_0x00[0x90];
    sDbMat_4AA0 mat;        // 0x90
};

struct sDbAnim_4AA0 {
    int pad0;
    sDbModelRef_4AA0 model;     // 0x4
    char pad_0x8[0x1E0];
    sDbMat_4AA0* mats;          // 0x1E8
    sDbItem_4AA0* items;        // 0x1EC
    sDbModelInfo_4AA0* info;    // 0x1F0
};

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_4AA0(sDbMat_4AA0* d, const sDbMat_4AA0* a, const sDbMat_4AA0* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    sDbMat_4AA0 result;
    for (int i = 0; i < 4; i++) {
        result.r[i].x = a->r[0].x * b->r[i].x + a->r[1].x * b->r[i].y + a->r[2].x * b->r[i].z + a->r[3].x * b->r[i].w;
        result.r[i].y = a->r[0].y * b->r[i].x + a->r[1].y * b->r[i].y + a->r[2].y * b->r[i].z + a->r[3].y * b->r[i].w;
        result.r[i].z = a->r[0].z * b->r[i].x + a->r[1].z * b->r[i].y + a->r[2].z * b->r[i].z + a->r[3].z * b->r[i].w;
        result.r[i].w = a->r[0].w * b->r[i].x + a->r[1].w * b->r[i].y + a->r[2].w * b->r[i].z + a->r[3].w * b->r[i].w;
    }
    *d = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0CopyMat_4AA0(sDbMat_4AA0* d, const sDbMat_4AA0* s)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(d), "r"(s)
        : "memory");
#else
    *d = *s;
#endif /* EE_INLINE_ASM */
}

static inline t4Vector row_4AA0(const sDbMat_4AA0* m, int i)
{
    return m->r[i];
}

static inline void mulv_4AA0(t4Vector& r, const t4Vector& a, const t4Vector& b)
{
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    r.z = a.z * b.z;
    r.w = a.w * b.w;
}

// Builds a part matrix: dst = parent * (local with its translation row scaled by s).
static inline void partMat_4AA0(sDbMat_4AA0* dst, const sDbMat_4AA0* parentMat, const sDbMat_4AA0* m, const t4Vector& s)
{
    sDbMat_4AA0 l;
    l.r[0] = row_4AA0(m, 0);
    l.r[1] = row_4AA0(m, 1);
    l.r[2] = row_4AA0(m, 2);
    t4Vector t;
    t4Vector r3 = m->r[3];
    mulv_4AA0(t, r3, s);
    l.r[3] = t;
    sDbMat_4AA0 tt;
    vu0MulMat_4AA0(&tt, parentMat, &l);
    vu0CopyMat_4AA0(dst, &tt);
}

// Scales the translation row of m by s.
static inline void scaleTrans_4AA0(sDbMat_4AA0* m, const t4Vector& s)
{
    t4Vector t;
    t4Vector r3 = m->r[3];
    mulv_4AA0(t, r3, s);
    m->r[3] = t;
}

// Rebuilds the world matrix of every part; animated parts take their local matrix from the next animation item.
extern "C" void tCrowdBlock3d_buildPartMatrices_4AA0(sDbAnim_4AA0* self) __asm__("tCrowdBlock3d_buildPartMatrices");
/**
 * Rebuilds the world matrix of every part of a crowd block's model.
 *
 * Walks the anim def's parts (+0x1F0: count +0x4, 16-byte parts at +0x8 with parent, animated flag and matrix). A
 * part's local matrix is the next animated mesh's frame matrix (+0x90) when the part is animated, otherwise its own
 * matrix; its translation row is scaled by the model's scale (+0x84). Child parts are multiplied by their parent's
 * result; the results go to the matrix buffer (+0x1E8).
 */
extern "C" void tCrowdBlock3d_buildPartMatrices_4AA0(sDbAnim_4AA0* self)
{
    sDbPart_4AA0* part = self->info->parts;
    float k = self->model.get()->scale;
    t4Vector scaleVec;
    scaleVec.x = k;
    scaleVec.y = k;
    scaleVec.z = k;
    scaleVec.w = 1.0f;
    int n = 0;
    for (int i = 0; i < self->info->count; i++, part++) {
        int parent = part->parent;
        if (part->animated != 0) {
            if (parent != tMeshHeirarchyRecord::kNoParent) {
                // PORT: pointer arithmetic done in int (gives the target's offset-first addu).
                sDbMat_4AA0* local = &((sDbItem_4AA0*)(n++ * (int)sizeof(sDbItem_4AA0) + (int)self->items))->mat;
                sDbMat_4AA0 combined;
                partMat_4AA0(&combined, &self->mats[parent], local, scaleVec);
                vu0CopyMat_4AA0(&self->mats[i], &combined);
            } else {
                vu0CopyMat_4AA0(&self->mats[i], &self->items[n++].mat);
                scaleTrans_4AA0(&self->mats[i], scaleVec);
            }
        } else {
            if (parent != tMeshHeirarchyRecord::kNoParent) {
                sDbMat_4AA0 combined;
                partMat_4AA0(&combined, &self->mats[parent], part->mat, scaleVec);
                vu0CopyMat_4AA0(&self->mats[i], &combined);
            } else {
                vu0CopyMat_4AA0(&self->mats[i], part->mat);
                scaleTrans_4AA0(&self->mats[i], scaleVec);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_render);
#ifdef SKIP_ASM
static inline tInstanceRecord* GetModel_44E18(unsigned int* ref)
{
    return ((sModelRef4730*)ref)->get();
}

static inline int IsLoaded_44E18(tInstanceRecord* m)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (m->m_SMap.m_uiSectionID == 0xFF)
        return 1;
    int ok = wc->m_WorldView.mp_SectionState[m->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[m->m_SMap.m_iHullID].m_State == 3 : 0;
}

/**
 * Draws every member of a crowd block.
 *
 * Skips free entries (id -1) and members whose world-cache page is not loaded. When +0x114 is 2 or more it first
 * selects the member's variant (tCrowdBlock3d_selectVariant with the entry's value) and draws the member through graphics-manager
 * slot 95 with the slot table (+0x118) and matrix buffer (+0x1E8); otherwise it draws through slot 96 with the matrix
 * buffer only.
 */
void tCrowdBlock3d::render()
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    unsigned int* ref = (unsigned int*)(&(this)->mMembers[0]);
    int off = 0;
    for (int i = 0; i < 32; ref += 2, i++, off += 8)
    {
        if (~*ref == 0)
            continue;
        tInstanceRecord* model = GetModel_44E18(ref);
        if (!IsLoaded_44E18(model))
            continue;
        if (*(int*)((char*)this + 0x114) >= 2)
        {
            tCrowdBlock3d_selectVariant((sDebounce4730*)this, *(int*)((char*)this + off + 0x10));
            ps2GraphicsMan->RenderModel(model, (const tMaterialBlockRecord*)((char*)this + 0x118), *(const t4Matrix*)&model->m_fmTransform, 1.0f, (const t4Matrix*)*(void**)((char*)this + 0x1E8), 0, 0);
        }
        else
        {
            ps2GraphicsMan->RenderModel(model, (const t4Matrix*)*(void**)((char*)this + 0x1E8), 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_writeToReplayFrame);
#ifdef SKIP_ASM
// Replay stream: vtable entry 1 writes, entry 2 reads (as the other replay writers and readers use it).
class cDebounceStream {
public:
    virtual void write(void* buf, int size);
    virtual void read(void* buf, int size);
};

/**
 * Writes a crowd block's member data (its first 268 bytes: count, model id, key, 32 entries) to a replay frame.
 *
 * @param replayStream  replay stream to write to (vtable entry 1)
 */
void tCrowdBlock3d::writeToReplayFrame(cBxReplayFrame* replayStream)
{
    replayStream->write((const char*)this, 268);
}
#endif

//100%
INCLUDE_ASM("object/crowdman3d", tCrowdBlock3d_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads a crowd block's member data back from a replay frame and rebuilds its animation.
 *
 * Reads the first 268 bytes (count, model id, key, 32 entries) through the stream's vtable entry 2, then frees
 * (tCrowdBlock3d_freeAnimation) and rebuilds (tCrowdBlock3d_buildAnimation) the animation data.
 *
 * @param replayStream  replay stream to read from
 */
void tCrowdBlock3d::readFromReplayFrame(cBxReplayFrame* replayStream)
{
    replayStream->read((char*)this, 268);
    tCrowdBlock3d_freeAnimation(this);
    tCrowdBlock3d_buildAnimation(this);
}
#endif
