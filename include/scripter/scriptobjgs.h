#ifndef SCRIPTER_SCRIPTOBJGS_H
#define SCRIPTER_SCRIPTOBJGS_H
#pragma interface

// cScriptObjGS: the NIS script object (object type 4) for the game-state manager track of a cut-scene: it is its own
// single script entity (GetNumScriptEntities 1, GetScriptEntity returns the object), takes InSeq entities of type 6
// (IsMatchingEntity) and on a key event fetches the entity's game-state frame (GetSSXGameStateManagerFrame) and
// ignores it (a release build: On Tour only asserts on it). One instance: cSSXScriptEngine::mObjectGameState (+0x910,
// scripter/ssxscriptengine.h), built by the engine ctor with cScriptObjGS_cScriptObjGS; the engine dtor inlines its
// dtor (stores both vtables, runs ~cScriptObject on +0x91C).
// EA's header is d:/ssx/code/source/scripter/scriptobjgs.h (July 2003 preview assert strings; scriptobjgs.cpp too).
// Retail methods: scripter/ssxscriptengine (0x0027BFD0 ctor .. 0x0027C050 OnInSeqKeyEvent) and
// scripter/all_in_one_scripter (0x002848D8 dtor, 0x00284940 GetNumScriptEntities, 0x00284948 GetScriptEntity).
//
// Size 0x1C: [R] cSSXScriptEngine's ctor builds it at +0x910 and its next member (mObjectEvent) is at +0x92C
// = 0x910 + 0x1C; the ctor writes 0x0-0x18. On Tour: 0x1C. No members of its own.
// Bases, in retail order (the ctor builds cScriptEntity, then cScriptObject at +0xC with type 4), as in cScriptObjEvent
// (scripter/scriptobjevent.h) and [P] the July 2003 preview's tables (_vt$12cScriptObjGS and
// _vt$12cScriptObjGS$13cScriptObject):
//   cScriptEntity (scripter/scriptentity.h, 0xC) at 0x00, the primary base: vptr 0x00 = cScriptObjGS_vtbl (0x004822E0,
//                 5 slots: 1/2 cScriptEntity_OnInSeqLock / OnInSeqRelease, 3 cScriptObjGS_OnInSeqKeyEvent,
//                 4 cScriptEntity_OnInSeqUpdate, 5 cScriptObjGS_IsMatchingEntity);
//   cScriptObject (scripter/scriptobj.h, 0x10) at 0x0C: vptr 0x18 = cScriptObjGS_cScriptObject_vtbl (1 the dtor,
//                 2/3 cScriptObject_Pause/ResumeObjScript, 4 cScriptObject_OnStartObjectUse__FPv, 5 cScriptObjGS_
//                 OnEndObjectUse, 6 GetNumScriptEntities, 7 GetScriptEntity; slots 1 and 5-7 carry delta -0xC, so they
//                 get the whole object).
//
// A real C++ class with real multiple inheritance (`#pragma interface`: no unit emits its vtables; the equates after
// the class bind g++'s names to the retail tables). Evidence tags:
//   [R] retail ctor cScriptObjGS_cScriptObjGS and dtor _$_12cScriptObjGS;
//   [P] tools/layout_xlate.py pairs the preview's dtor with retail's (0x0 and 0x18 unchanged); the preview keeps
//       GetScriptEntity / GetNumScriptEntities out of line, with no field access;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cScriptObjGS : cScriptObject, 0x1C; cScriptEntity; cScriptObject).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"
#include "scripter/scriptentity.h"
#include "scripter/scriptobj.h"

struct cScriptObjGS : public cScriptEntity, public cScriptObject {
    // cScriptEntity 0x00: the vptr 0x00 [R] cScriptObjGS_vtbl (ctor and dtor); mDBID 0x04 [R] cScriptEntity ctor -1;
    //   mpEntity 0x08 [R] cScriptEntity ctor 0
    // cScriptObject 0x0C: mObjType 0x0C [R] the ctor's base gets 4 (game state); mObjID 0x10; mInUse 0x14 [U]
    //   OnEndObjectUse calls cScriptObject::OnEndObjectUse; the vptr 0x18 [R] cScriptObjGS_cScriptObject_vtbl (ctor and
    //   dtor); [P] the paired dtor stores it at 0x18 in both builds
    // No members of its own.

    // Methods ([O] On Tour's names and parameters), each bound to its retail symbol by an asm label; the overrides of
    // the two bases' slots.
    cScriptObjGS() __asm__("cScriptObjGS_cScriptObjGS");
    virtual ~cScriptObjGS();                                                    // cScriptObject 1 (_$_12cScriptObjGS)
    virtual void OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits)
        __asm__("cScriptObjGS_OnInSeqKeyEvent");                                // cScriptEntity 3
    virtual bool IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
        __asm__("cScriptObjGS_IsMatchingEntity");                               // cScriptEntity 5
    virtual void OnEndObjectUse(int playerID) __asm__("cScriptObjGS_OnEndObjectUse");             // cScriptObject 5
    virtual int GetNumScriptEntities() __asm__("cScriptObjGS_GetNumScriptEntities");             // cScriptObject 6
    virtual cScriptEntity* GetScriptEntity(int index) __asm__("cScriptObjGS_GetScriptEntity");   // cScriptObject 7
};

CHECK_SIZE(cScriptObjGS, 0x1C);
// The byte offset of the cScriptObject part's vptr (that part at +0xC, its vptr after its data): for the engine dtor's
// hand-inlined copy of ~cScriptObjGS (scripter/datamanager.cpp), which stores it itself.
#define SCRIPTOBJGS_SCRIPTOBJECT_VPTR 0x18
RETAIL_VTABLE_ALIAS("_vt$12cScriptObjGS", "cScriptObjGS_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cScriptObjGS$13cScriptObject", "cScriptObjGS_cScriptObject_vtbl")

extern void* cScriptObjGS_cScriptObject_vtbl[];
extern void* cScriptObjGS_vtbl[];

#endif /* SCRIPTER_SCRIPTOBJGS_H */
