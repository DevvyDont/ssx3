#ifndef SCRIPTER_SCRIPTENTITY_H
#define SCRIPTER_SCRIPTENTITY_H
#pragma interface

// cScriptEntity: the "actor" side of a NIS script binding. A script object (cScriptObjRider, cScriptObjCameraManager,
// cScriptObjEvent, cScriptObjGS, ...) has one or more of these; the InSeq player locks a cScriptPlayerEntity onto one
// (OnInSeqLock / OnInSeqRelease) and calls its key-event / update hooks while the script runs.
// EA's header is d:/ssx/code/source/scripter/scriptentity.h (July 2003 preview assert strings; scriptentity.cpp too).
// Retail methods: scripter/bxscriptengine.cpp (0x282F60 ctor .. 0x283060 ResumeEntityScript) and
// scripter/all_in_one_scripter.cpp (0x284850 GetPlayer .. 0x284888 IsMatchingEntity).
// Base cInSeqCommEntity (inseq/scriptplayerentity.h: the InSeq player's per-entity interface, the vptr only), so the
// vptr is at 0x0 and the data after it (g++ 2.95 puts a class's vptr after its own data: the base's vptr comes first).
// Retail vtable cScriptEntity_vtbl (D_00482418, 5 slots, no destructor: 1 OnInSeqLock, 2 OnInSeqRelease, 3 OnInSeqKeyEvent,
// 4 OnInSeqUpdate, 5 IsMatchingEntity); subclasses cScriptEntityCamera (0x14: + mSubType 0xC, mpCamManager 0x10) and the
// script objects that inherit it (cScriptObjRider at +0x0, cScriptObjCameraManager at +0x10).
//
// Size 0xC: never allocated on its own; [R] cScriptEntity_cScriptEntity__FPv writes 0x0-0x8, and every derived class
// places its next member at +0xC (cScriptEntityCamera's mSubType, cScriptObjRider's cScriptObject part, the camera
// manager's mEntityCameras at 0x10 + 0xC). On Tour: 0xC with the same member offsets.
//
// A real C++ class (`#pragma interface`: no unit emits its vtable; the equate after the class binds g++'s name to the
// retail table), the virtuals in the retail slot order. Evidence tags:
//   [R] retail ctor cScriptEntity_cScriptEntity__FPv;
//   [P] the preview's inline accessors GetDatabaseID (lw 0x4) and GetPlayer (lw 0x8) (tools/layout_xlate.py: no paired
//       method to measure a shift, and the retail out-of-line copies read the same offsets);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cScriptEntity 0xC: mDBID 0x4, mpEntity 0x8; cInSeqCommEntity 0x4, no members).

#include "layout.h"
#include "inseq/scriptplayerentity.h"

struct cScriptEntity : public cInSeqCommEntity {
    // cInSeqCommEntity: the vptr 0x0 [R] cScriptEntity_vtbl (ctor); subclasses store their own
    int mDBID;                     // 0x4 [O]; [P] GetDatabaseID (lw); [R] ctor -1; [U] cScriptEntity_GetDatabaseID (lw),
                                   //      cScriptEntity_SetDatabaseID (sw), cScriptEntity_ClearDatabaseID (sw -1)
    cScriptPlayerEntity* mpEntity; // 0x8 [O]; [P] GetPlayer (lw); [R] ctor 0; [U] OnInSeqLock stores the entity,
                                   //      OnInSeqRelease clears it; IsPlaying tests it; DetachEntity / PauseEntityScript /
                                   //      ResumeEntityScript / cScriptEntity_GetPlayer read it

    // Methods ([O] On Tour's names and parameters), each bound to its retail symbol by an asm label; the virtuals in
    // cScriptEntity_vtbl's slot order (1-4 override cInSeqCommEntity's).
    cScriptEntity() __asm__("cScriptEntity_cScriptEntity__FPv");
    virtual void OnInSeqLock(cScriptPlayerEntity* pEntity, int type) __asm__("cScriptEntity_OnInSeqLock");       // 1
    virtual void OnInSeqRelease(cScriptPlayerEntity* pEntity, int type) __asm__("cScriptEntity_OnInSeqRelease"); // 2
    virtual void OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits)
        __asm__("cScriptEntity_OnInSeqKeyEvent");                                                                // 3
    virtual void OnInSeqUpdate(cScriptPlayerEntity* pEntity, int type, float currFrame, float frameDelta,
                               int eventBits) __asm__("cScriptEntity_OnInSeqUpdate");                            // 4
    virtual bool IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
        __asm__("cScriptEntity_IsMatchingEntity");                                                               // 5
    bool IsPlaying() __asm__("cScriptEntity_IsPlaying__FPv");
    void DetachEntity() __asm__("cScriptEntity_DetachEntity");
    void PauseEntityScript() __asm__("cScriptEntity_PauseEntityScript");
    void ResumeEntityScript() __asm__("cScriptEntity_ResumeEntityScript");
    cScriptPlayerEntity* GetPlayer() __asm__("cScriptEntity_GetPlayer");
    int GetDatabaseID() __asm__("cScriptEntity_GetDatabaseID");
    void SetDatabaseID(int databaseId) __asm__("cScriptEntity_SetDatabaseID");
    void ClearDatabaseID() __asm__("cScriptEntity_ClearDatabaseID");
};

CHECK_OFFSET(cScriptEntity, mDBID, 0x4);
CHECK_OFFSET(cScriptEntity, mpEntity, 0x8);
CHECK_SIZE(cScriptEntity, 0xC);
__asm__("_vt$13cScriptEntity = cScriptEntity_vtbl");   // g++'s name for the retail vtable

#endif /* SCRIPTER_SCRIPTENTITY_H */
