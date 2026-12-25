#ifndef VISUALFX_ATTACHEDEMITTERFX_H
#define VISUALFX_ATTACHEDEMITTERFX_H
#pragma interface

// cAttachedEmitterFX: a rider's attached particle emitters (the bolt-on / snow trail sprays that follow the rider's
// bones). EA's source: d:/ssx/code/source/visualfx/attachedemitterfx.cpp (preview assert path). The class name: the
// preview's linkonce ShouldDisableSnowTrailSpray__18cAttachedEmitterFX, read/writeToReplayFrame__18cAttachedEmitterFX
// and _vt$18cAttachedEmitterFX; retail's allocation tag "AttachedEmitterFX". No On Tour class.
//
// Size 0xA8: [R] the cRider ctor does cAttachedEmitterFX::cAttachedEmitterFX(cMemMan_alloc(168, "AttachedEmitterFX"), self) and stores the
// result in cRider::mAttachedEmitterFX; the front-end rider builds one with cAttachedEmitterFX::cAttachedEmitterFX
// (src/visualfx/attachedemitterfx.cpp).
// No base class with data; the vptr sits at the end (0xA4): vtable cAttachedEmitterFX_vtbl (slot 1 the dtor
// _$_18cAttachedEmitterFX). Methods: cAttachedEmitterFX::cAttachedEmitterFX / cAttachedEmitterFX::cAttachedEmitterFX (ctors), cAttachedEmitterFX::init (shared set-up),
// cAttachedEmitterFX::clearDisableSnowTrailSpray, _$_18cAttachedEmitterFX, cAttachedEmitterFX::ShouldDisableSnowTrailSpray.
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table). The data
// members' names are ours (from their uses; no On Tour class).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"          // __builtin_delete (the destructor's delete)

struct cAnimModel;
struct cFERider;
struct cRider;
struct tAttachedEmitterTypeData;

struct cBaseClass_DynamicEmitter;    // render/particle.h

struct cAttachedEmitterFX {
    int mBonesLookedUp;             // 0x000 [U] cAttachedEmitterFX::lookUpBones fills mBoneIndices and sets it, cAttachedEmitterFX::setModel
                                    //       clears it with a new model, cAttachedEmitterFX_update tests it (name ours)
    int mBoneIndices[26];           // 0x004 [U] bone indices into mModel's matrices, one per attach point
                                    //       (cAttachedEmitterFX::lookUpBones; cAttachedEmitterFX_update reads them) (name ours)
    cBaseClass_DynamicEmitter* mEmitters[10]; // 0x06C [R] cAttachedEmitterFX::init clears the 10 emitter slots; the
                                    //       dtor deletes each through its virtual destructor; [U]
                                    //       cAttachedEmitterFX::createEmitter fills a free one with a
                                    //       cAttachedDynamicEmitter (a cBaseClass_DynamicEmitter subclass, 0x210 bytes)
                                    //       (name ours)
    cAnimModel* mModel;             // 0x094 [R] both ctors store 0; [U] cAttachedEmitterFX::setModel stores the cAnimModel
                                    //       the emitters follow (name ours)
    cRider* mRider;                 // 0x098 [R] cAttachedEmitterFX::cAttachedEmitterFX stores the owning cRider; cAttachedEmitterFX::cAttachedEmitterFX stores
                                    //       0 (name ours)
    cFERider* mFERider;             // 0x09C [R] cAttachedEmitterFX::cAttachedEmitterFX stores the front-end rider; cAttachedEmitterFX::cAttachedEmitterFX
                                    //       stores 0 (name ours)
    int mDisableSnowTrailSpray;     // 0x0A0 [U] cAttachedEmitterFX::ShouldDisableSnowTrailSpray returns it;
                                    //       cAttachedEmitterFX::clearDisableSnowTrailSpray clears it; cAttachedEmitterFX_update sets it while an emitter
                                    //       sits on attach point 25 (name ours)
    // vptr at 0x0A4: [R] cAttachedEmitterFX_vtbl (both ctors and the dtor store it)

    cAttachedEmitterFX(cRider* rider);
    cAttachedEmitterFX(cFERider* feRider);
    virtual ~cAttachedEmitterFX();

    // Methods bound to their retail symbols by asm labels.
    int ShouldDisableSnowTrailSpray();
    void init();
    void lookUpBones();
    void setModel(cAnimModel* model);
    void clearDisableSnowTrailSpray();
    void update() __asm__("cAttachedEmitterFX_update");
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
