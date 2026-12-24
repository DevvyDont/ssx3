#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "world/worldview.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "render/particle.h"
#include "object/modifierblock.h"
#include "object/physicsmodifier.h"
#include "bx/math3d.h"
#include "object/particlenode.h"
#include "replay/bxreplayframe.h"
#include "object/multiparticle.h"
#include "object/positionmodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "world/world.h"
#include "object/effectmodifier.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "util/objectinterface.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"
#include "object/animframe.h"
#include "object/animdeltanode.h"
#include "object/railmannode.h"
#include "object/animcombonode.h"
#include "world/worldcache.h"
#include "bx/mathconst.h"

//100%
INCLUDE_ASM("object/multiparticle", __17cMultiParticleMan);
#ifdef SKIP_ASM
/**
 * Constructs the multi-particle manager and makes it the global instance.
 *
 * Stores this in cMultiParticleMan::TheMultiParticleMan and clears its four words.
 */
cMultiParticleMan::cMultiParticleMan()
{
    int i;
    cMultiParticleMan::TheMultiParticleMan = ((void*)this);
    for (i = 0; i < 4; i++) {
        Particles[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", _$_17cMultiParticleMan);
#ifdef SKIP_ASM
/**
 * Destroys the multi-particle manager: deletes each of its up to 4 cMultiParticle and clears the global
 * cMultiParticleMan::TheMultiParticleMan that points at the manager.
 */
cMultiParticleMan::~cMultiParticleMan()
{
    int i;
    for (i = 0; i < 4; i++) {
        delete Particles[i];
    }
    cMultiParticleMan::TheMultiParticleMan = 0;
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_addParticle);
#ifdef SKIP_ASM
extern "C" void* __14cMultiParticlePvi(cMultiParticle* mem, void* particleData, int maxInst);

/**
 * Creates the cMultiParticle for slot @p i if the slot is empty (On Tour addParticle(int id, tParticleData* pdata,
 * int numInst)).
 *
 * Allocates 0x50 bytes (tag str_MultiParticle, "MultiParticle") and runs the cMultiParticle constructor (cMultiParticle::cMultiParticle) with
 * @p pdata and @p numInst. An occupied slot is left alone; @p i is not range-checked against the 4 slots.
 *
 * @param i  the slot index (On Tour id)
 * @param pdata  the tParticleData the particles use
 * @param numInst  how many instances the cMultiParticle can track (On Tour numInst)
 */
void cMultiParticleMan::addParticle(int i, tParticleData* pdata, int numInst)
{
    void** slot = (void**)&Particles[i];
    if (*slot == 0) {
        *slot = new ("MultiParticle", 0x20000000, 0) cMultiParticle(pdata, numInst);
    }
}
#endif


//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_addInst__FPvii);
#ifdef SKIP_ASM
/**
 * Adds an instance to one of the multi-particle manager's four systems (cMultiParticle_addInst on Particles[particleIndex]).
 *
 * @param particleIndex  system index (0-3)
 * @param instId  instance id to add
 */
void cMultiParticleMan::addInst(int particleIndex, int instId)
{
    cMultiParticle_addInst((sParticleList*)Particles[particleIndex], instId);
}
#endif


//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_remInst__FPvii);
#ifdef SKIP_ASM
/**
 * Removes an instance from one of the multi-particle manager's four systems (cMultiParticle_remInst on
 * Particles[particleIndex]).
 *
 * @param particleIndex  system index (0-3)
 * @param instId  instance id to remove
 */
void cMultiParticleMan::remInst(int particleIndex, int instId)
{
    Particles[particleIndex]->remInst(instId);
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_reset);
#ifdef SKIP_ASM
/**
 * Deletes all of the multi-particle manager's particle systems.
 *
 * For each of the 4 slots (Particles, +0x0..+0xC) a non-null system is deleted, and the slot is cleared. Called on a
 * partial restart (cGame_partialRestart) and before a replay frame is restored.
 */
void cMultiParticleMan::reset()
{
    int i;
    for (i = 0; i < 4; i++) {
        delete Particles[i];
        Particles[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_unloadSection);
#ifdef SKIP_ASM
extern "C" void cMultiParticle_unloadSection(void* p, void* arg);

/**
 * Drops a world section's instances from all four multi-particle systems.
 *
 * Calls cMultiParticle_unloadSection on each system in Particles that exists. cGame_sectionUnloading calls it.
 *
 * @param sectionId  world section being unloaded
 */
void cMultiParticleMan::unloadSection(void* sectionId)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (Particles[i] != 0) {
            cMultiParticle_unloadSection(Particles[i], sectionId);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_update);
#ifdef SKIP_ASM
/**
 * Updates every multi-particle system the manager holds.
 *
 * Calls cMultiParticle_update() on each non-null slot of Particles (+0x0..+0xC, 4 slots). Run every game frame by
 * cGame_update.
 */
void cMultiParticleMan::update()
{
    int i;
    for (i = 0; i < 4; i++) {
        if (Particles[i] != 0) {
            Particles[i]->update();
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_render);
#ifdef SKIP_ASM
/**
 * Renders each of the manager's four multi-particle slots that holds an object.
 */
void cMultiParticleMan::render()
{
    int i;
    for (i = 0; i < 4; i++) {
        if (Particles[i] != 0) {
            Particles[i]->render();
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the multi-particle manager's four slots to a replay frame, each as a present flag and then its data.
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cMultiParticleMan::writeToReplayFrame(cBxReplayFrame* stream)
{
    int i;
    for (i = 0; i < 4; i++) {
        int has = Particles[i] != 0;
        stream->write((const char*)&has, 4);
        if (has) {
            Particles[i]->writeToReplayFrame(stream);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/multiparticle", cMultiParticleMan_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void* cMultiParticle_cMultiParticle1(cMultiParticle* mem, cBxReplayFrame* stream);

/**
 * Restores the multi-particle systems from a replay frame.
 *
 * Deletes the current systems (reset()), then for each of the 4 slots reads a 4-byte used flag through the
 * frame's virtual read (slot 2); a used slot gets a new cMultiParticle (0x50 bytes, "MultiParticle") built from the
 * frame by cMultiParticle_cMultiParticle1, an unused one is left null. The counterpart of cMultiParticleMan_writeToReplayFrame.
 *
 * @param stream  the replay frame to read from (On Tour data)
 */
void cMultiParticleMan::readFromReplayFrame(cBxReplayFrame* stream)
{
    int i;
    reset();
    for (i = 0; i < 4; i++) {
        int has;
        stream->read((char*)&has, 4);
        if (has) {
            cMultiParticle* mem = (cMultiParticle*)cMemMan_alloc(80, "MultiParticle", 0x20000000, 0);
            Particles[i] = mem->cMultiParticle1(stream);
        } else {
            Particles[i] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", __14cMultiParticlePvi);
#ifdef SKIP_ASM
struct sQuad_7DD8 {
    float v[4];

    sQuad_7DD8() {}
    sQuad_7DD8(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
} __attribute__((aligned(16)));




/**
 * Constructs a multi-particle system for up to a given number of instances.
 *
 * Sets MaxInst to the given maximum and NumInst to 0, copies the 216-byte particle data into a new "Particle" block,
 * sets up the emitter and id list (cMultiParticle_setupMultiParticle), then copies BoundBox from the emitter and Offset
 * from the emitter position with w = 0.
 *
 * @param particleData  particle data (tParticleData, 216 bytes)
 * @param maxInst  maximum instance count
 */
cMultiParticle::cMultiParticle(void* particleData, int maxInst)
{
    cMultiParticle* self = this;
    self->MaxInst = maxInst;
    self->NumInst = 0;
    tParticleData* buf = (tParticleData*)cMemMan_alloc(216, "Particle", 0x20000000, 0);
    self->Particle = buf;
    MEM_copy(buf, particleData, 216);
    self->setupMultiParticle();
    cStaticEmitter* emitter = self->Emitter;
    *(sQuad_7DD8*)&self->BoundBox = *(sQuad_7DD8*)&emitter->BoundBox.MinPoint;
    *(sQuad_7DD8*)&self->BoundBox.MaxPoint = *(sQuad_7DD8*)&emitter->BoundBox.MaxPoint;
    *(sQuad_7DD8*)&self->Offset = sQuad_7DD8(emitter->Emitter.X0.x, emitter->Emitter.X0.y, emitter->Emitter.X0.z, 0.0f);
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_cMultiParticle1);
#ifdef SKIP_ASM
static inline void read_357E80(cBxReplayFrame* stream, void* dst, int n)
{
    stream->read((char*)dst, n);
}

/**
 * Constructs a multi-particle system from a replay frame.
 *
 * Reads MaxInst and NumInst, a new 216-byte "Particle" block, sets up the emitter (cMultiParticle_setupMultiParticle)
 * and lets it read its state (cStaticEmitter_readFromReplayFrame), then reads Offset, BoundBox and NumInst instance
 * ids.
 *
 * @param stream  replay stream to read from
 * @return mem
 */
cMultiParticle* cMultiParticle::cMultiParticle1(cBxReplayFrame* stream)
{
    cMultiParticle* self = this;
    sQuad_7DD8* ab = (sQuad_7DD8*)&self->BoundBox;
    read_357E80(stream, self, 4);
    read_357E80(stream, &self->NumInst, 4);
    tParticleData* buf = (tParticleData*)cMemMan_alloc(216, "Particle", 0x20000000, 0);
    self->Particle = buf;
    read_357E80(stream, buf, 216);
    self->setupMultiParticle();
    self->Emitter->readFromReplayFrame(stream);
    read_357E80(stream, (sQuad_7DD8*)&self->Offset, 0x10);
    read_357E80(stream, ab, 0x20);
    if (self->NumInst > 0) {
        read_357E80(stream, self->InstIds, self->NumInst * 4);
    }
    return self;
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", _$_14cMultiParticle);
#ifdef SKIP_ASM
/**
 * Destroys a cMultiParticle: deletes Particle, frees the InstIds buffer and deletes the Emitter through its virtual
 * destructor.
 */
cMultiParticle::~cMultiParticle()
{
    operator_delete((int*)Particle);
    void* buf = InstIds;
    if (buf != 0) {
        cMemMan_free(buf);
    }
    delete Emitter;
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_setupMultiParticle);
#ifdef SKIP_ASM
// PORT: array new bound to the tagged allocator
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

struct sMPRef {
    unsigned int id;
    sMPRef() : id(0xFFFFFFFF) {}
};


/**
 * Allocates a multi-particle effect's instance-id table and its static emitter, and sets the emitter up.
 *
 * InstIds (+0xC) becomes MaxInst (+0x0) ids ("InstIds"), all -1; Emitter (+0x10) a 0x190-byte cStaticEmitter
 * ("Emitter", constructed by cStaticEmitter_cStaticEmitter), set up by cStaticEmitter_setupEmitter (On Tour setupEmitter) with an identity
 * transform and the particle data (+0x8).
 */
void cMultiParticle::setupMultiParticle()
{
    sMPRef** slot = &(*(sMPRef**)&InstIds);
    *slot = new ("InstIds", 0x20000000, 0) sMPRef[MaxInst];
    Emitter = new ("Emitter", 0x20000000, 0) cStaticEmitter;
    for (int i = 0; i < MaxInst; i++) {
        InstIds[i] = tResourceID::Invalid();
    }
    Emitter->setupEmitter(t4mat_Identity, Particle);
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_update);
#ifdef SKIP_ASM
/**
 * Advances the multi-particle's static emitter by one 1/60-second frame.
 *
 * Calls cStaticEmitter_update() on the emitter that offset 0x10 points to.
 */
void cMultiParticle::update()
{
    Emitter->update(1.0f / 60.0f);
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_unloadSection);
#ifdef SKIP_ASM
/**
 * Drops a world section's instances from a multi-particle system.
 *
 * Removes every id in InstIds (+0xC, NumInst +0x4) whose low byte is the section, moving the last id into the hole and
 * rechecking it; a removed last entry becomes -1.
 *
 * @param key  world section id
 */
void cMultiParticle::unloadSection(unsigned int key)
{
    int i;
    for (i = 0; i < NumInst; i++) {
        if (InstIds[i].m_bfRID.m_uiSectionID == key) {
            NumInst--;
            if (i < NumInst) {
                InstIds[i] = InstIds[NumInst];
                i--;
            } else {
                InstIds[i] = tResourceID::Invalid();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_addInst);
#ifdef SKIP_ASM
struct sParticleList {
    int capacity; // 0x0
    int count;    // 0x4
    int field_0x8;
    int* items;   // 0xc
};

/**
 * Adds an instance id to a multi-particle system when it has room (NumInst below MaxInst).
 *
 * @param list  the multi-particle system
 * @param item  instance id to add
 */
extern "C" void cMultiParticle_addInst(sParticleList* list, int item)
{
    int n = list->count;
    if (n < list->capacity) {
        list->items[n] = item;
        list->count = n + 1;
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_remInst);
#ifdef SKIP_ASM
/**
 * Removes an instance id from a multi-particle system.
 *
 * Finds the first matching id in InstIds, decrements NumInst and moves the last id into its place (or sets the slot to
 * -1 when it was last).
 *
 * @param key  instance id to remove
 */
// Removes the first entry equal to key, filling the hole with the last entry.
void cMultiParticle::remInst(unsigned int key)
{
    int i;
    for (i = 0; i < NumInst; i++) {
        if (InstIds[i].m_uiRID == key) {
            NumInst--;
            // the do/while(0) wrapper (a compiled-out macro block) is needed to match register allocation
            do {
                if (i < NumInst) {
                    InstIds[i] = InstIds[NumInst];
                } else {
                    InstIds[i] = tResourceID::Invalid();
                }
                return;
            } while (0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_render);
#ifdef SKIP_ASM

static inline void* refToPtr58260(unsigned int p)
{
    return (void*)(p << 2);
}

// The record in slot uid of a section table's type list: the tag keeps its address >> 2 (0 = not loaded).
static inline void* lookup58260(cWorldCacheTable* table, int type, unsigned int uid)
{
    unsigned int p = table->m_pCacheTable[type].m_pDataTag[uid].m_bfuiMemLoc;
    if (p == 0) {
        return 0;
    }
    return refToPtr58260(p);
}

// The instance record @p rid names (cache type 3), or 0 when its section or record is not loaded.
static inline tInstanceRecord* instanceRecord58260(const tResourceID& rid, cWorld* world)
{
    unsigned int id = rid.m_uiRID;
    cWorldCacheTable* table = world->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table == 0) {
        return 0;
    }
    return (tInstanceRecord*)lookup58260(table, 3, id >> 8);
}

// The instance's position: the last row of its world transform (16-byte aligned in the record).
static inline t4Vector instancePos58260(const tInstanceRecord* inst)
{
    return *(const t4Vector*)inst->m_fmTransform.m[3];
}


/**
 * Draws the multi-particle effect once at each loaded instance it is attached to.
 *
 * For each of the NumInst (+0x4) ids in InstIds (+0xC) whose instance record is loaded in the world, calls
 * cStaticEmitter_render() with BoundBox (+0x20) moved by the record's position (record +0x40), drawing at
 * that position plus Offset (+0x40).
 */
void cMultiParticle::render()
{
    for (int i = 0; i < NumInst; i++) {
        tInstanceRecord* inst = instanceRecord58260(InstIds[i], (cWorld*)cObjectInterface_getWorld());
        if (inst != 0) {
            tBoundBox bounds = BoundBox;
            Vec4AddInPlaceSplitByValue(bounds.MinPoint, instancePos58260(inst));
            Vec4AddInPlaceSplitByValue(bounds.MaxPoint, instancePos58260(inst));
            Emitter->render(bounds, Vec4Add(instancePos58260(inst), Offset));
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/multiparticle", cMultiParticle_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a multi-particle effect to a replay frame: its counts, particle data, emitter, offset, bound box and
 * instance ids.
 *
 * In order: MaxInst and NumInst (4 bytes each), the 0xD8-byte particle data (+0x8), the emitter
 * (cStaticEmitter_writeToReplayFrame), Offset (+0x40), BoundBox (+0x20) and, when NumInst > 0, the first
 * NumInst entries of InstIds.
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void cMultiParticle::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)this, 4);
    stream->write((const char*)&NumInst, 4);
    stream->write((const char*)Particle, 216);
    Emitter->writeToReplayFrame(stream);
    stream->write((const char*)&Offset, 0x10);
    stream->write((const char*)&BoundBox, 0x20);
    if (NumInst > 0) {
        stream->write((const char*)InstIds, NumInst << 2);
    }
}
#endif
