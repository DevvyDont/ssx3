#ifndef SCRIPTER_SCRIPTOBJRIDER_H
#define SCRIPTER_SCRIPTOBJRIDER_H
#pragma interface

// cScriptObjRider: a rider's NIS script object. Every cRider is one (cRider_cRider builds it at cRider+0x6D0 with
// cScriptObjRider_cScriptObjRider; ai/rider.h's mScriptObjRiderVtbl / mScriptObjectVtbl / mScriptMatrix are its fields).
// When a cut-scene script takes the rider (OnStartObjectUse) it builds the base transform the script animates from
// (actor header offset/rotations + the script's anchor) and binds the script's animation and sound banks.
// EA's source is d:/ssx/code/source/scripter/scriptobjrider.cpp (July 2003 preview assert strings). Retail methods:
// scripter/ssxscriptengine.cpp (0x27F968 ctor .. 0x280560 IsSuitableRole) and scripter/all_in_one_scripter.cpp
// (0x284AE8 dtor .. 0x284B78 GetBaseRotZ).
// Bases, in retail order (the ctor builds cScriptEntity, then cScriptObject at +0xC with type 3), [P] the July 2003
// preview's tables (_vt$15cScriptObjRider and _vt$15cScriptObjRider$13cScriptObject):
//   cScriptEntity (scripter/scriptentity.h, 0xC) at 0x00, the primary base: vptr 0x00 = cScriptObjRider_vtbl
//                 (D_00481FD8: 1-4 cScriptEntity's OnInSeq* hooks, 5 cScriptObjRider_IsMatchingEntity,
//                 6 GetAttachedRider = __pure_virtual, cRider overrides it);
//   cScriptObject (0x10) at 0x0C: mObjType, mObjID, mInUse, vptr 0x18 = cScriptObjRider_cScriptObject_vtbl (1 dtor,
//                 2/3 cScriptObject_Pause/ResumeObjScript, 4 OnStartObjectUse, 5 OnEndObjectUse,
//                 6 GetNumScriptEntities, 7 GetScriptEntity; slots 1 and 4-7 carry delta -0xC, so they get the whole
//                 object).
// (cScriptObjCameraManager, scripter/scriptobjcammgr.h, has the two bases the other way round.)
//
// Size 0x80: never allocated on its own; [R] cRider's next field after it (mAudioBraking, ai/rider.h 0x750) is at
// 0x6D0 + 0x80, and the last member reached is mBaseRotZ (0x78) in a 16-byte-aligned class (t4Matrix). On Tour: 0x80.
//
// A real C++ class with real multiple inheritance (`#pragma interface`: no unit emits its vtables; the equates after
// the class bind g++'s names to the retail tables); ai/rider.h's cRider still writes it out flat. Evidence tags:
//   [R] retail ctor cScriptObjRider_cScriptObjRider and dtor _$_15cScriptObjRider;
//   [P] the preview's paired methods via tools/layout_xlate.py (dtor and OnEndObjectUse: 0x0/0x18/0x1C/0x20/0x70-0x78
//       unchanged) and its inline accessors GetBaseRotX/Y/Z (lwc1 0x70/0x74/0x78);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cScriptObjRider 0x80: mpAnimBankInfo 0x1C, mpSoundBankInfo 0x20, mBaseTransform 0x30,
//       mBaseRot* 0x70-0x78; cScriptEntity; cScriptObject).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/memman.h"
#include "scripter/scriptentity.h"
#include "scripter/scriptobj.h"

struct cScriptPlayerMain;
struct tScriptAnimBankInfo;
struct tScriptSoundBankInfo;

struct cRider;

struct cScriptObjRider : public cScriptEntity, public cScriptObject {
    // cScriptEntity 0x00: the vptr 0x00 [R] cScriptObjRider_vtbl (ctor and dtor); [U] IsMatchingEntity calls slot 6
    //   (GetAttachedRider); mDBID 0x04 [R] cScriptEntity ctor -1; mpEntity 0x08 [R] cScriptEntity ctor 0; [U]
    //   OnStartObjectUse reads the bound entity's actor / script headers through it
    // cScriptObject 0x0C: mObjType 0x0C [R] the ctor's base gets 3 (rider); mObjID 0x10; mInUse 0x14 [U] OnStart/
    //   OnEndObjectUse call the base's; the vptr 0x18 [R] cScriptObjRider_cScriptObject_vtbl (ctor and dtor)
    // --- cScriptObjRider
    tScriptAnimBankInfo* mpAnimBankInfo;  // 0x1C [O]; [R] ctor 0; [U] OnStartObjectUse binds the script's anim bank
                                          //      (cSSXScriptEngine_GetAnimationBankInfo), OnEndObjectUse clears it;
                                          //      ScriptAnimIDToGameAnimInfo reads its bank (+0x4) and ID table (+0x10)
    tScriptSoundBankInfo* mpSoundBankInfo; // 0x20 [O]; [R] ctor 0; [U] OnStartObjectUse binds it, OnEndObjectUse clears it;
                                          //      ScriptSoundIDToGameSoundInfo reads its bank (+0x4)
    char unk_24[0xC];                     // 0x24 alignment gap before the 16-byte-aligned matrix
    t4Matrix mBaseTransform;              // 0x30 [O]; [R] ctor copies t4mat_Identity (lqc2/sqc2); [U] OnStartObjectUse builds it,
                                          //      OnEndObjectUse resets it; cScriptObjRider_GetBaseTransform returns &mBaseTransform
    float mBaseRotX;                      // 0x70 [O]; [P] GetBaseRotX (lwc1); [R] ctor 0 (sw $0); [U] OnStartObjectUse (lwc1/swc1)
    float mBaseRotY;                      // 0x74 [O]; [P] GetBaseRotY (lwc1); [R] ctor 0; [U] OnStartObjectUse
    float mBaseRotZ;                      // 0x78 [O]; [P] GetBaseRotZ (lwc1); [R] ctor 0; [U] OnStartObjectUse
    char unk_7C[0x4];                     // 0x7C padding to the 16-byte class alignment

    // Methods ([O] On Tour's names and parameters), each bound to its retail symbol by an asm label; the overrides of
    // the two bases' slots, and GetAttachedRider (cScriptObjRider_vtbl slot 6, pure here: cRider's own).
    cScriptObjRider() __asm__("cScriptObjRider_cScriptObjRider");
    virtual ~cScriptObjRider();                                             // cScriptObject 1 (_$_15cScriptObjRider)
    virtual bool IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
        __asm__("cScriptObjRider_IsMatchingEntity");                        // cScriptEntity 5
    virtual cRider* GetAttachedRider() = 0;                                 // cScriptEntity 6 (new)
    virtual void OnStartObjectUse(int playerID) __asm__("cScriptObjRider_OnStartObjectUse");     // cScriptObject 4
    virtual void OnEndObjectUse(int playerID) __asm__("cScriptObjRider_OnEndObjectUse");         // cScriptObject 5
    virtual int GetNumScriptEntities() __asm__("cScriptObjRider_GetNumScriptEntities");         // cScriptObject 6
    virtual cScriptEntity* GetScriptEntity(int index) __asm__("cScriptObjRider_GetScriptEntity"); // cScriptObject 7
    t4Matrix* GetBaseTransform() __asm__("cScriptObjRider_GetBaseTransform");
    void ScriptAnimIDToGameAnimInfo(int scriptAnimId, int& gameAnimIndex, int& gameAnimBankId)
        __asm__("cScriptObjRider_ScriptAnimIDToGameAnimInfo__FPviT0T0");
    void ScriptSoundIDToGameSoundInfo(int scriptSoundId, int& gameSoundIndex, int& gameSoundBankId)
        __asm__("cScriptObjRider_ScriptSoundIDToGameSoundInfo__FPviT0T0");
    bool IsSuitableRole(cRider* rider, int id, cScriptPlayerMain* playerMain) __asm__("cScriptObjRider_IsSuitableRole");
    float GetBaseRotX() __asm__("cScriptObjRider_GetBaseRotX");
    float GetBaseRotY() __asm__("cScriptObjRider_GetBaseRotY");
    float GetBaseRotZ() __asm__("cScriptObjRider_GetBaseRotZ");
};

CHECK_OFFSET(cScriptObjRider, mpAnimBankInfo, 0x1C);
CHECK_OFFSET(cScriptObjRider, mpSoundBankInfo, 0x20);
CHECK_OFFSET(cScriptObjRider, unk_24, 0x24);
CHECK_OFFSET(cScriptObjRider, mBaseTransform, 0x30);
CHECK_OFFSET(cScriptObjRider, mBaseRotX, 0x70);
CHECK_OFFSET(cScriptObjRider, mBaseRotY, 0x74);
CHECK_OFFSET(cScriptObjRider, mBaseRotZ, 0x78);
CHECK_OFFSET(cScriptObjRider, unk_7C, 0x7C);
CHECK_SIZE(cScriptObjRider, 0x80);
RETAIL_VTABLE_ALIAS("_vt$15cScriptObjRider", "cScriptObjRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cScriptObjRider$13cScriptObject", "cScriptObjRider_cScriptObject_vtbl")

extern void* cScriptObjRider_cScriptObject_vtbl[];
extern void* cScriptObjRider_vtbl[];

#endif /* SCRIPTER_SCRIPTOBJRIDER_H */
