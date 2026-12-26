#ifndef VISUALFX_ATTACHEDEMITTERFX_H
#define VISUALFX_ATTACHEDEMITTERFX_H
#pragma interface

// cAttachedEmitterFX: particle emitters that go with a rider's bones. docs/classes/attachedemitterfx.md says where the
// names and offsets come from.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"          // __builtin_delete (the destructor's delete)

struct cAnimModel;
struct cFERider;
struct cRider;
struct tAttachedEmitterTypeData;

struct cAttachedDynamicEmitter;     // render/particle.h

// Where on a rider an emitter can sit: the bones, and the board as a whole, 75 units from its middle to both ends, or
// anywhere along its length (names ours; lookUpBones has the bones' own).
enum eEmitterAttachPoint {
    kAttach_Head = 0, kAttach_Neck = 1, kAttach_UpperSpine = 2, kAttach_MiddleSpine = 3, kAttach_LowerSpine = 4,
    kAttach_Hips = 5, kAttach_ClavicleLeft = 6, kAttach_BicepLeft = 7, kAttach_BicepTwistLeft = 8,
    kAttach_ForearmLeft = 9, kAttach_HandLeft = 10, kAttach_ClavicleRight = 11, kAttach_BicepRight = 12,
    kAttach_BicepTwistRight = 13, kAttach_ForearmRight = 14, kAttach_HandRight = 15, kAttach_ThighLeft = 16,
    kAttach_ShinLeft = 17, kAttach_FootLeft = 18, kAttach_ThighRight = 19, kAttach_ShinRight = 20,
    kAttach_FootRight = 21, kAttach_Board = 22, kAttach_BoardNose = 23, kAttach_BoardTail = 24,
    kAttach_BoardLength = 25, kNumAttachPoints = 26
};

struct cAttachedEmitterFX {
    enum { kMaxEmitters = 10, kNumEmitterTypes = 20 };      // (names ours)
    int mBonesLookedUp;             // 0x000 0: a new model, so mBoneIndices is out of date
    int mBoneIndices[kNumAttachPoints];           // 0x004 by eEmitterAttachPoint
    cAttachedDynamicEmitter* mEmitters[kMaxEmitters]; // 0x06C
    cAnimModel* mModel;             // 0x094
    cRider* mRider;                 // 0x098 or
    cFERider* mFERider;             // 0x09C
    int mDisableSnowTrailSpray;     // 0x0A0 an emitter takes its place

    cAttachedEmitterFX(cRider* rider);
    cAttachedEmitterFX(cFERider* feRider);
    virtual ~cAttachedEmitterFX();

    int ShouldDisableSnowTrailSpray();
    void init();
    void lookUpBones();
    void setModel(cAnimModel* model);
    void clearDisableSnowTrailSpray();
    void update();
    void render();
    int createEmitter(int typeIndex, int boneIndex);
    void deleteEmitter(int idx);
    void stopEmitter(int emitterIndex);
    void resumeEmitter(int emitterIndex);
    void disableEmitter(int emitterIndex);
    void enableEmitter(int emitterIndex);
    static void loadEmitterTypes();
    static void freeEmitterTypes();
    static void writeToReplayFrame();
    static void readFromReplayFrame();
    static void fillEmitterTypes0To9();
    static void fillEmitterTypes10To19();
    static void freeEmitterTypes0To9();         // both empty (names ours)
    static void freeEmitterTypes10To19();

    static int mInstanceCount __asm__("cAttachedEmitterFX_mInstanceCount");
    static tAttachedEmitterTypeData* mEmitterDataArray __asm__("cAttachedEmitterFX_mEmitterDataArray");
};

CHECK_OFFSET(cAttachedEmitterFX, mBonesLookedUp, 0x000);
CHECK_OFFSET(cAttachedEmitterFX, mBoneIndices, 0x004);
CHECK_OFFSET(cAttachedEmitterFX, mEmitters, 0x06C);
CHECK_OFFSET(cAttachedEmitterFX, mModel, 0x094);
CHECK_OFFSET(cAttachedEmitterFX, mRider, 0x098);
CHECK_OFFSET(cAttachedEmitterFX, mFERider, 0x09C);
CHECK_OFFSET(cAttachedEmitterFX, mDisableSnowTrailSpray, 0x0A0);
CHECK_SIZE(cAttachedEmitterFX, 0xA8);
RETAIL_VTABLE_ALIAS("_vt$18cAttachedEmitterFX", "cAttachedEmitterFX_vtbl")

#endif /* VISUALFX_ATTACHEDEMITTERFX_H */
