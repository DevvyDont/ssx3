#ifndef SCRIPTER_SCRIPTOBJTRANSITION_H
#define SCRIPTER_SCRIPTOBJTRANSITION_H
#pragma interface

// cScriptObjTransition: the script object "transition" (object type 2): a cut-scene script's request for a screen
// transition (fade / wipe) of one player's view, with the camera manager that owns it. A script starts one with
// SetTransition (the in, hold and out lengths arrive in frames and are kept in seconds, / 60), Update advances its
// clock and ends it once in + hold + out have passed. Starting / ending call the object's own OnStartObjectUse /
// OnEndObjectUse (vtable slots 4 / 5), which cTransitionMan overrides to run the real screen transition.
// cTransitionMan (visualfx/transitionman.h) derives from it at +0x10 and writes these members inline under the same
// names; no other retail instance exists (cScriptObjCameraManager::mpTransitionObject points at a cTransitionMan's).
// EA's source: d:/ssx/code/source/scripter/scriptobjtransition.cpp (July 2003 preview assert strings). Retail methods:
// scripter/bxscriptengine (0x00282CD0 ctor .. 0x00282F30 ResumeObjScript) and scripter/all_in_one_scripter
// (0x00284AA8 dtor .. 0x00284AE0 GetScriptEntity).
//
// Size 0x30: [R] the ctor writes up to 0x2C (mInfo.currTime), and cTransitionMan's own members start at 0x10 + 0x30
// (mNumPause at 0x40, cTransitionMan_cTransitionMan); [O] On Tour: 0x30 with the same offsets.
// Base cScriptObject (scripter/scriptobj.h, 0x10) at 0x00, written out inline: the ctor runs
// cScriptObject_cScriptObject__FPvi(self, 2), then stores cScriptObjTransition_vtbl (0x00482060, 9 slots: 1 dtor,
// 2 PauseObjScript, 3 ResumeObjScript, 4/5 cScriptObject_OnStart/OnEndObjectUse__FPv, 6 GetNumScriptEntities,
// 7 GetScriptEntity, 8 IsTransitionPending and 9 GetViewIndex = __pure_virtual) at 0xC.
//
// A FLAT layout, like main/game.h. Evidence tags:
//   [R] retail ctor cScriptObjTransition_cScriptObjTransition (and cScriptObject_cScriptObject__FPvi);
//   [P] the July 2003 preview's inline accessor GetCameraManager (lw 0x10; tools/layout_xlate.py has no paired
//       method touching `this`, and the retail out-of-line copy reads the same offset);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cScriptObjTransition 0x30: mpCameraManager 0x10, mPlayerID 0x14, mInfo 0x18;
//       tScriptObjTransitionInfo 0x18). tScriptObjTransitionInfo is defined in visualfx/transitionman.h (included here);
//       it could move into this header, with transitionman.h including it.

#include "layout.h"
#include "bx/memman.h"                  // __builtin_delete (the destructors' delete)
#include "scripter/scriptobj.h"

struct cScriptObjCameraManager;
struct cScriptEntity;

// A script transition's kind (tScriptObjTransitionInfo::transition). [O] On Tour's enum eScriptTransition, names and
// values. [R] cScriptObjTransition's ctor stores Num (9), and SetTransition treats Num as "no transition".
enum eScriptTransition {
    keScriptTransition_CameraBlend = 0,
    keScriptTransition_Fade = 1,
    keScriptTransition_WipeLeft = 2,
    keScriptTransition_WipeRight = 3,
    keScriptTransition_WipeUp = 4,
    keScriptTransition_WipeDown = 5,
    keScriptTransition_WipeCircle = 6,
    keScriptTransition_CrossFade = 7,
    keScriptTransition_Cut = 8,
    keScriptTransition_Num = 9
};

// A script transition's colour (tScriptObjTransitionInfo::transitionColour, tVideoDB::transitionColour). [O] On Tour's
// enum eScriptTransitionColour, names and values; [U] cSSXScriptEngine_MakeTransitionObject makes Black (1, 0, 0, 0)
// and White (1, 1, 1, 1) in tARGB's A, R, G, B order.
enum eScriptTransitionColour {
    keScriptTransitionColour_Black = 0,
    keScriptTransitionColour_White = 1
};

// The script's transition request (On Tour tScriptObjTransitionInfo, 0x18). [R] cScriptObjTransition's ctor stores
// transition = 9 and zeroes the rest; [U] cTransitionMan_OnStartObjectUse reads all six (it passes outTime (+0xC) as
// StartTransition's inTime and inTime (+0x4) as its outTime).
struct tScriptObjTransitionInfo {
    int transition;                 // 0x00 [O] eScriptTransition; [U] 7 = screen-grab transition
    float inTime;                   // 0x04 [O]
    float holdTime;                 // 0x08 [O]
    float outTime;                  // 0x0C [O]
    int transitionColour;           // 0x10 [O]; [U] passed to cSSXScriptEngine_MakeTransitionObject
    float currTime;                 // 0x14 [O]; [U] OnStartObjectUse/update copy it to mfCurrentTime
};

CHECK_OFFSET(tScriptObjTransitionInfo, transition, 0x00);
CHECK_OFFSET(tScriptObjTransitionInfo, inTime, 0x04);
CHECK_OFFSET(tScriptObjTransitionInfo, holdTime, 0x08);
CHECK_OFFSET(tScriptObjTransitionInfo, outTime, 0x0C);
CHECK_OFFSET(tScriptObjTransitionInfo, transitionColour, 0x10);
CHECK_OFFSET(tScriptObjTransitionInfo, currTime, 0x14);
CHECK_SIZE(tScriptObjTransitionInfo, 0x18);


struct cScriptObjTransition : public cScriptObject {
    // cScriptObject (scripter/scriptobj.h, 0x10; its ctor gets 2, keScriptObjectType_Transition): the vptr at 0x0C,
    //   [R] cScriptObjTransition_vtbl (ctor); [U] SetTransition1 calls slots 5 (end) and 4 (start) through it
    cScriptObjCameraManager* mpCameraManager; // 0x10 [O]; [P] GetCameraManager (lw); [R] ctor 0; [U]
                                              //      SetCameraManager__FPvi stores it (declared int), GetCameraManager;
                                              //      Pause/ResumeObjScript call its cScriptObject slots 2/3 (vptr +0xC)
    int mPlayerID;                            // 0x14 [O]; [R] ctor -1; [U] SetTransition1 stores the owning player
                                              //      (-1 when ended), Update runs only while >= 0, IsInUseByPlayer
    tScriptObjTransitionInfo mInfo;           // 0x18 [O]; [R] ctor: transition 9 (none), the rest 0 (sw $0 into the
                                              //      float members); [U] SetTransition1 stores transition, inTime /
                                              //      holdTime / outTime (frames / 60, swc1), transitionColour, currTime 0;
                                              //      SetTransition__FPvii reads transitionColour (0x28); Update reads the
                                              //      three times (lwc1) and advances currTime (0x2C); GetTransitionInfo
                                              //      returns &mInfo

    // Methods ([O] On Tour's names and parameters), each bound to its retail symbol by an asm label; the virtuals in
    // cScriptObjTransition_vtbl's slot order. Slot 1 is the implicit destructor (its out-of-line copy is
    // cScriptObjTransition__cScriptObjTransition), 4 and 5 are cScriptObject's, 8 and 9 are pure (cTransitionMan's).
    cScriptObjTransition() __asm__("cScriptObjTransition_cScriptObjTransition");
    virtual void PauseObjScript() __asm__("cScriptObjTransition_PauseObjScript");                        // 2
    virtual void ResumeObjScript() __asm__("cScriptObjTransition_ResumeObjScript");                      // 3
    virtual int GetNumScriptEntities() __asm__("cScriptObjTransition_GetNumScriptEntities");             // 6
    virtual cScriptEntity* GetScriptEntity(int index) __asm__("cScriptObjTransition_GetScriptEntity");   // 7
    virtual int IsTransitionPending() = 0;                                                               // 8
    virtual int GetViewIndex() = 0;                                                                      // 9
    void Update(float frameDelta) __asm__("cScriptObjTransition_Update");
    void SetCameraManager(cScriptObjCameraManager* pManager) __asm__("cScriptObjTransition_SetCameraManager__FPvi");
    void SetTransition(int playerID, eScriptTransition transition, float currFrame, float outFrames, float inFrames,
                       float holdFrames) __asm__("cScriptObjTransition_SetTransition__FPvii");
    void SetTransition(int playerID, eScriptTransition transition, int transitionColour, float currFrame,
                       float outFrames, float inFrames, float holdFrames)
        __asm__("cScriptObjTransition_SetTransition1");
    bool IsInUseByPlayer(int playerID) __asm__("cScriptObjTransition_IsInUseByPlayer");
    cScriptObjCameraManager* GetCameraManager() __asm__("cScriptObjTransition_GetCameraManager");
    tScriptObjTransitionInfo* GetTransitionInfo() __asm__("cScriptObjTransition_GetTransitionInfo");
};

CHECK_OFFSET(cScriptObjTransition, mpCameraManager, 0x10);
CHECK_OFFSET(cScriptObjTransition, mPlayerID, 0x14);
CHECK_OFFSET(cScriptObjTransition, mInfo, 0x18);
CHECK_SIZE(cScriptObjTransition, 0x30);
__asm__("_vt$20cScriptObjTransition = cScriptObjTransition_vtbl");   // g++'s name for the retail vtable

#endif /* SCRIPTER_SCRIPTOBJTRANSITION_H */
