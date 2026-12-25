#ifndef MAIN_CROWDMAN3D_H
#define MAIN_CROWDMAN3D_H

// cCrowdMan3d: the 3D crowd manager (name ours: the allocation tag "CrowdMan3d", the global TheCrowdMan3d and
// cGame::CrowdMan3d, main/game.h). Five crowd blocks; each animates one crowd model's members (world instances
// attached by script) with a shared mesh animation. One instance: cGame_load (main/game) allocates it and
// cGame_purge destroys it (flags 3). Retail code: object/crowdman3d (cCrowdMan3d::cCrowdMan3d 0x00343A68 ..
// tCrowdBlock3d_readFromReplayFrame). No On Tour class, no preview assert path.
//
// Size 0x9C4: [R] cGame_load: operator new(2500, "CrowdMan3d") + cCrowdMan3d::cCrowdMan3d, which builds five 0x1F4-byte
// blocks; the destructor cCrowdMan3d::~cCrowdMan3d destroys five. No vtable, no base class.
//
// A FLAT layout. Evidence tags: [R] the constructor / destructor and the block reset tCrowdBlock3d_reset; [U] how retail code
// uses the field (src/object/crowdman3d.cpp). Names are ours.

#include "layout.h"
#include "bx/memory.h"
#include "world/resourceid.h"

struct sDebounce4730;
struct tModelRecord;
struct cMeshAnimFrame;


// One crowd member slot (8 bytes).
struct tCrowdMember3d {
    tResourceID mInstanceId;        // 0x0 [R] the ctor and tCrowdBlock3d_reset store -1 (free); [U]
                                    //     cCrowdMan3d_removeMember finds the
                                    //     member by its instance id and frees the slot (-1)
    int mValue;                     // 0x4 [R] tCrowdBlock3d_reset zeroes it
};

CHECK_OFFSET(tCrowdMember3d, mInstanceId, 0x0);
CHECK_OFFSET(tCrowdMember3d, mValue, 0x4);
CHECK_SIZE(tCrowdMember3d, 0x8);

// One crowd block (0x1F4 bytes).
struct cBxReplayFrame;

struct tCrowdBlock3d {
    // A free id (name ours): [R] the ctor and tCrowdBlock3d_reset store it in mModelId, mKey and every member's mInstanceId;
    // [U] a block is in use while its mKey is not kFree.
    enum { kFree = 0xFFFFFFFF };
    int mNumMembers;                // 0x000 [R] tCrowdBlock3d_reset zeroes it; [U] cCrowdMan3d_removeMember decrements it and empties
                                    //       the block at 0
    tResourceID mModelId;           // 0x004 [R] the ctor and tCrowdBlock3d_reset store -1; [U]
                                    //       tCrowdBlock3d_setModel stores the
                                    //       crowd model's instance id
    unsigned int mKey;              // 0x008 [R] tCrowdBlock3d_reset stores -1; [U] the block is in use while it is not -1
                                    //       (cCrowdMan3d_update, cCrowdMan3d_render); the replay functions write / read it
    tCrowdMember3d mMembers[32];    // 0x00C [R] the ctor and tCrowdBlock3d_reset free all 32
    // 0x10C..0x1F3: the animation state (names ours; [U] tCrowdBlock3d_buildAnimation fills it, its views
    // sDbOwner_43A8 / sDebounceOwner49F0).
    char unk_10C[0x4];              // 0x10C [U] buildAnimation: the number of animated meshes (mpMeshAnims entries)
    int mNumMaterials;              // 0x110 [R] reset clears it; [U] buildAnimation: the model's material count
    int mFirstMaterialKind;         // 0x114 [R] reset clears it; [U] buildAnimation: the first word of the first
                                    //       material's data; tCrowdBlock3d_render draws with the block's own
                                    //       material block (0x118) when it is >= 2
    char unk_118[0xC4];             // 0x118 [U] the block's material block copy (render passes it to RenderModel)
    float mAnimTime;                // 0x1DC [R] reset clears it; [U] setModel clears it, updateAnimation advances
                                    //       it by mAnimStep and wraps it at the animation length (0x1E0)
    char unk_1E0[0x4];              // 0x1E0 [U] buildAnimation: the animation length (the model's m_fAnimTime)
    int unk_1E4;                    // 0x1E4 [U] setModel sets it: 1 / TimerHz (updateAnimation's time step)
    void* mpAnimMats;               // 0x1E8 [R] reset clears it; [U] buildAnimation: new[] "AnimMats" (one matrix per
                                    //       mesh)
    cMeshAnimFrame* mpMeshAnims;    // 0x1EC [R] reset clears it; [U] buildAnimation: new cMeshAnimFrame[]
                                    //       ("CrowdAnimMesh"), updateAnimation updates each
    tModelRecord* mpModel;          // 0x1F0 [R] reset clears it; [U] buildAnimation: the crowd instance's m_Model

    tCrowdBlock3d() { reset(); }
    ~tCrowdBlock3d() { destroy(); }
    void addMember(tResourceID id);         // into the first free slot, if there is one
    void removeMember(tResourceID id);

    // Methods bound to their retail symbols by asm labels.
    void removeSectionMembers(unsigned int sectionId) __asm__("func_00344898");
    void freeAnimation() __asm__("tCrowdBlock3d_freeAnimation");
    void destroy() __asm__("tCrowdBlock3d_destroy__FPv");
    void reset() __asm__("tCrowdBlock3d_reset");
    void setModel(int modelId) __asm__("tCrowdBlock3d_setModel");
    void render() __asm__("tCrowdBlock3d_render");
    void writeToReplayFrame(cBxReplayFrame* replayStream) __asm__("tCrowdBlock3d_writeToReplayFrame");
    void readFromReplayFrame(cBxReplayFrame* replayStream) __asm__("tCrowdBlock3d_readFromReplayFrame");
};

CHECK_OFFSET(tCrowdBlock3d, mNumMembers, 0x000);
CHECK_OFFSET(tCrowdBlock3d, mModelId, 0x004);
CHECK_OFFSET(tCrowdBlock3d, mKey, 0x008);
CHECK_OFFSET(tCrowdBlock3d, mMembers, 0x00C);
CHECK_OFFSET(tCrowdBlock3d, unk_10C, 0x10C);
CHECK_OFFSET(tCrowdBlock3d, mNumMaterials, 0x110);
CHECK_OFFSET(tCrowdBlock3d, mFirstMaterialKind, 0x114);
CHECK_OFFSET(tCrowdBlock3d, unk_118, 0x118);
CHECK_OFFSET(tCrowdBlock3d, mAnimTime, 0x1DC);
CHECK_OFFSET(tCrowdBlock3d, unk_1E0, 0x1E0);
CHECK_OFFSET(tCrowdBlock3d, unk_1E4, 0x1E4);
CHECK_OFFSET(tCrowdBlock3d, mpAnimMats, 0x1E8);
CHECK_OFFSET(tCrowdBlock3d, mpMeshAnims, 0x1EC);
CHECK_OFFSET(tCrowdBlock3d, mpModel, 0x1F0);
CHECK_SIZE(tCrowdBlock3d, 0x1F4);

struct cBxReplayFrame;


struct cCrowdMan3d {
    tCrowdBlock3d mBlocks[5];       // 0x000 [R] the ctor resets all five (tCrowdBlock3d_reset); the dtor frees each block's
                                    //       animation data and destroys the five (tCrowdBlock3d_destroy)

    // Methods bound to their retail symbols by asm labels.
    void addMember(tResourceID id) __asm__("func_00343C60");
    void removeMember(tResourceID id) __asm__("cCrowdMan3d_removeMember");
    void removeSectionMembers(unsigned int sectionId) __asm__("cCrowdMan3d_removeSectionMembers");
    void update() __asm__("cCrowdMan3d_update");
    void render() __asm__("cCrowdMan3d_render");
    void writeToReplayFrame(cBxReplayFrame* replayStream) __asm__("cCrowdMan3d_writeToReplayFrame");
    void readFromReplayFrame(cBxReplayFrame* replayStream) __asm__("cCrowdMan3d_readFromReplayFrame");
    void clearAllBlocks() __asm__("cCrowdMan3d_clearAllBlocks");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cCrowdMan3d() __asm__("__11cCrowdMan3d");
    ~cCrowdMan3d();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cCrowdMan3d, mBlocks, 0x000);
CHECK_SIZE(cCrowdMan3d, 0x9C4);

extern cCrowdMan3d* TheCrowdMan3d;

extern "C" void tCrowdBlock3d_selectVariant(sDebounce4730* self, int index);
extern "C" void tCrowdBlock3d_updateAnimation(void* elem);

#endif /* MAIN_CROWDMAN3D_H */
