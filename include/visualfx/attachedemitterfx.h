#ifndef VISUALFX_ATTACHEDEMITTERFX_H
#define VISUALFX_ATTACHEDEMITTERFX_H
#pragma interface

// cAttachedEmitterFX: a rider's attached particle emitters (the bolt-on / snow trail sprays that follow the rider's
// bones). EA's source: d:/ssx/code/source/visualfx/attachedemitterfx.cpp (preview assert path). The class name: the
// preview's linkonce ShouldDisableSnowTrailSpray__18cAttachedEmitterFX, read/writeToReplayFrame__18cAttachedEmitterFX
// and _vt$18cAttachedEmitterFX; retail's allocation tag "AttachedEmitterFX". No On Tour class.
//
// Size 0xA8: [R] the cRider ctor does cAttachedEmitterFX_cAttachedEmitterFX(cMemMan_alloc(168, "AttachedEmitterFX"), self) and stores the
// result in cRider::mAttachedEmitterFX; the front-end rider builds one with cAttachedEmitterFX_cAttachedEmitterFX1
// (src/visualfx/attachedemitterfx.cpp).
// No base class with data; the vptr sits at the end (0xA4): vtable cAttachedEmitterFX_vtbl (slot 1 the dtor
// _$_18cAttachedEmitterFX). Methods: cAttachedEmitterFX_cAttachedEmitterFX / cAttachedEmitterFX_cAttachedEmitterFX1 (ctors), cAttachedEmitterFX_init (shared set-up),
// cAttachedEmitterFX_clearDisableSnowTrailSpray, _$_18cAttachedEmitterFX, cAttachedEmitterFX_ShouldDisableSnowTrailSpray.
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
    int mBonesLookedUp;             // 0x000 [U] cAttachedEmitterFX_lookUpBones fills mBoneIndices and sets it, cAttachedEmitterFX_setModel
                                    //       clears it with a new model, cAttachedEmitterFX_update tests it (name ours)
    int mBoneIndices[26];           // 0x004 [U] bone indices into mModel's matrices, one per attach point
                                    //       (cAttachedEmitterFX_lookUpBones; cAttachedEmitterFX_update reads them) (name ours)
    cBaseClass_DynamicEmitter* mEmitters[10]; // 0x06C [R] cAttachedEmitterFX_init clears the 10 emitter slots; the dtor
                                    //       deletes each through its virtual destructor; [U] cAttachedEmitterFX_createEmitter
                                    //       fills a free one with a cAttachedDynamicEmitter (a
                                    //       cBaseClass_DynamicEmitter subclass, 0x210 bytes) (name ours)
    cAnimModel* mModel;             // 0x094 [R] both ctors store 0; [U] cAttachedEmitterFX_setModel stores the cAnimModel
                                    //       the emitters follow (name ours)
    cRider* mRider;                 // 0x098 [R] cAttachedEmitterFX_cAttachedEmitterFX stores the owning cRider; cAttachedEmitterFX_cAttachedEmitterFX1 stores
                                    //       0 (name ours)
    cFERider* mFERider;             // 0x09C [R] cAttachedEmitterFX_cAttachedEmitterFX1 stores the front-end rider; cAttachedEmitterFX_cAttachedEmitterFX
                                    //       stores 0 (name ours)
    int mDisableSnowTrailSpray;     // 0x0A0 [U] cAttachedEmitterFX_ShouldDisableSnowTrailSpray returns it;
                                    //       cAttachedEmitterFX_clearDisableSnowTrailSpray clears it; cAttachedEmitterFX_update sets it while an emitter
                                    //       sits on attach point 25 (name ours)
    // vptr at 0x0A4: [R] cAttachedEmitterFX_vtbl (both ctors and the dtor store it)

    cAttachedEmitterFX(cRider* rider) __asm__("cAttachedEmitterFX_cAttachedEmitterFX");
    cAttachedEmitterFX(cFERider* feRider) __asm__("cAttachedEmitterFX_cAttachedEmitterFX1");
    virtual ~cAttachedEmitterFX();

    // Methods bound to their retail symbols by asm labels.
    int ShouldDisableSnowTrailSpray() __asm__("cAttachedEmitterFX_ShouldDisableSnowTrailSpray");
    void init() __asm__("cAttachedEmitterFX_init");
    void lookUpBones() __asm__("cAttachedEmitterFX_lookUpBones");
    void setModel(cAnimModel* model) __asm__("cAttachedEmitterFX_setModel");
    void clearDisableSnowTrailSpray() __asm__("cAttachedEmitterFX_clearDisableSnowTrailSpray");
    void update() __asm__("cAttachedEmitterFX_update");
    void render() __asm__("cAttachedEmitterFX_render");
    int createEmitter(int typeIndex, int boneIndex) __asm__("cAttachedEmitterFX_createEmitter");
    void deleteEmitter(int idx) __asm__("cAttachedEmitterFX_deleteEmitter");
    void stopEmitter(int emitterIndex) __asm__("cAttachedEmitterFX_stopEmitter");
    void resumeEmitter(int emitterIndex) __asm__("cAttachedEmitterFX_resumeEmitter");
    void disableEmitter(int emitterIndex) __asm__("cAttachedEmitterFX_disableEmitter");
    void enableEmitter(int emitterIndex) __asm__("cAttachedEmitterFX_enableEmitter");
    static void loadEmitterTypes() __asm__("cAttachedEmitterFX_loadEmitterTypes");
    static void freeEmitterTypes() __asm__("cAttachedEmitterFX_freeEmitterTypes");
    static void writeToReplayFrame() __asm__("cAttachedEmitterFX_writeToReplayFrame");
    static void readFromReplayFrame() __asm__("cAttachedEmitterFX_readFromReplayFrame");
    static void fillEmitterTypes0To9() __asm__("cAttachedEmitterFX_fillEmitterTypes0To9");
    static void fillEmitterTypes10To19() __asm__("cAttachedEmitterFX_fillEmitterTypes10To19");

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
