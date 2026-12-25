#ifndef VISUALFX_TRANSITIONMAN_H
#define VISUALFX_TRANSITIONMAN_H
#pragma interface

// cTransitionMan: one view's screen-transition manager (fade/wipe in, hold, fade out, optionally over a screen grab),
// both a scene node (cObjNode: update/render are its slots 2 and 4) and the script object "transition"
// (cScriptObjTransition: scripts start it through OnStartObjectUse). cGame::load allocates one per view; script,
// rider and AI code start/end transitions on it. EA's source: d:/ssx/code/source/visualfx/transitionman.cpp (preview
// asserts); retail methods are in the visualfx/transitionman splat unit (0x2E4228..0x2E4CAC) plus five one-line
// getters in visualfx/all_in_one_visualfx (0x2F7FD8..0x2F7FF8).
// Size 0x84: retail cMemMan_alloc(0x84, "cTransitionMan") in cGame::load (src/main/game.cpp); On Tour 0x7C (its
// cObjNode is 4 bytes smaller and its bools are bytes).
// Bases: cObjNode (0x00-0x10, see object/instancenode.h) and cScriptObjTransition at +0x10 (0x30 bytes: cScriptObject
// 0x10 = mObjType/mObjID/mInUse + vptr, then cScriptObjTransition's own members), both real bases.
// Vtables: cTransitionMan_vtbl (0x00488158, 13 cObjNode slots; slot 1 dtor, 2 update, 4 render) at 0x0C and
// cTransitionMan_cScriptObjTransition_vtbl (the cScriptObjTransition-in-cTransitionMan vtable; slots dtor,
// OnStartObjectUse, OnEndObjectUse, IsTransitionPending, GetViewIndex carry delta -0x10, so those methods get the whole
// object) at 0x1C.
//
// Its own members follow the two bases (every field at its retail offset). Evidence tags:
//   [R] retail constructor cTransitionMan_cTransitionMan (with cObjNode::cObjNode and
//       cScriptObjTransition_cScriptObjTransition / cScriptObject_cScriptObject__FPvi on +0x10), the destructor
//       _$_14cTransitionMan and the 0x84 allocation;
//   [P] the July 2003 preview's inline accessors via tools/layout_xlate.py (preview == retail for every offset seen):
//       IsTransitionActive lw 0x44, IsUsingTexture lw 0x60, IsWaitingForScreenGrab lw 0x64, GetViewIndex lw 0x74
//       ("seen"), GetTransitionInitiator lw 0x78 (bracketed); retail keeps them out of line (visualfx/worldlightman);
//   [U] how retail code uses the field (src/visualfx/transitionman.cpp and the retail asm);
//   [O] SSX On Tour's DWARF (cObjNode, cScriptObject, cScriptObjTransition, tScriptObjTransitionInfo,
//       tScreenGrabHandle, cTransitionMan): cTransitionMan's own members in On Tour's order, each On Tour offset + 4
//       up to mfOutTime, + 4/+ 8 after the two byte bools.

#include "layout.h"
#include "vtable.h"
#include "object/objnode.h"
#include "scripter/scriptobjtransition.h"

struct cObjNode;
struct cScriptObjCameraManager;
struct cTransitionObj;

// Who started a transition (cTransitionMan::mCurrentInitiator). [O] On Tour's enum eTransitionInitiator, names and
// values. [R] the ctor and EndTransition store Invalid (0); [U] the script data manager starts its transitions as NIS
// (2) (cDataManager in scripter/datamanager), and cRider::cancelRiderTransitions ends only a Rider (1) one.
enum eTransitionInitiator {
    eTransitionInitiator_Invalid = 0,
    eTransitionInitiator_Rider = 1,
    eTransitionInitiator_NIS = 2,
    eTransitionInitiator_Other = 3
};


// A grabbed screen texture (On Tour tScreenGrabHandle, 0x8; ctor: mMemory 0, mTextureId -1). The graphics manager's
// slots 59 (create), 60 (release) and 61 take its address.
struct tScreenGrabHandle {
    char* mMemory;                  // 0x0 [O]; [R] cTransitionMan's ctor zeroes it
    int mTextureId;                 // 0x4 [O]; [R] ctor -1; [U] -1 = no grab (StartTransition, EndTransition test ~id)

    // mTextureId when no screen grab is held (name ours): [R] cTransitionMan's ctor; [U]
    // cPS2GraphicsMan::RemoveScreenGrabTexture frees only another id and stores it back.
    enum { kNoScreenGrab = -1 };
};

CHECK_OFFSET(tScreenGrabHandle, mMemory, 0x0);
CHECK_OFFSET(tScreenGrabHandle, mTextureId, 0x4);
CHECK_SIZE(tScreenGrabHandle, 0x8);

struct cTransitionMan : public cObjNode, public cScriptObjTransition {
    // cObjNode (object/objnode.h, 0x10): the vptr at 0x0C, [R] cTransitionMan_vtbl (ctor and dtor).
    // cScriptObjTransition (scripter/scriptobjtransition.h, 0x30) at +0x10: its cScriptObject vptr at 0x1C,
    //   [R] cTransitionMan_cScriptObjTransition_vtbl (ctor and dtor; cScriptObjTransition_vtbl from the base ctor);
    //   [U] update: mInUse (0x18) > 0 -> the script drives the time; OnStartObjectUse reads mInfo (0x28-0x38, lw),
    //   update reads mInfo.currTime (lwc1 0x3C)
    // --- cTransitionMan (On Tour 0x3C)
    int mNumPause;                  // 0x40 [O]; [R] ctor 0; [U] PauseTransition counts it up/down, update skips while
                                    //       nonzero, EndTransition clears it
    int mbPlayingTransition;        // 0x44 [O] bool (word); [P] IsTransitionActive (lw 0x44); [R] ctor 0; [U]
                                    //       StartTransition
                                    //       1, EndTransition 0, update/render/GetTransitionTimeLeft test it
    float mfCurrentTime;            // 0x48 [O]; [U] StartTransition 0 (sw $0), update advances it (lwc1/swc1),
                                    //       OnStartObjectUse copies mInfo.currTime, render/GetTransitionTimeLeft read
                                    //       it
    cTransitionObj* mTransitionIn;  // 0x4C [O]; [R] ctor 0; [U] StartTransition stores it, EndTransition deletes it
                                    //       (virtual slot 1, flags 3), render draws it
    cTransitionObj* mTransitionOut; // 0x50 [O]; [R] ctor 0; [U] as mTransitionIn; StartTransitionOut adds one to a
                                    //       running
                                    //       transition
    float mfInTime;                 // 0x54 [O]; [U] StartTransition; render/update/GetTransitionTimeLeft sum the three
                                    //       times
    float mfHoldTime;               // 0x58 [O]; [U] StartTransition; render
    float mfOutTime;                // 0x5C [O]; [U] StartTransition, StartTransitionOut; render
    int mUsingScreenGrab;           // 0x60 [O] bool (word; On Tour 0x5C); [P] IsUsingTexture (lw 0x60); [R] ctor 0;
                                    //       [U] StartTransition = useScreenGrab, EndTransition 0, IsTransitionPending
    int mRequestingScreenGrab;      // 0x64 [O] bool (word; On Tour 0x5D); [P] IsWaitingForScreenGrab (lw 0x64); [R]
                                    //       ctor 0;
                                    //       [U] StartTransition 1 with a grab, render clears it after grabbing (slot
                                    //       61)
    tScreenGrabHandle mScreenGrabHandle; // 0x68 [O]; [R] ctor 0 / -1; [U] &handle passed to graphics slots 59/60/61
                                    //       (StartTransition, dtor, update, render); EndTransition tests mTextureId
    float* mExternalTimePercentage; // 0x70 [O]; [R] ctor 0; [U] StartTransition stores it, EndTransition clears it,
                                    //       update
                                    //       derefs it (time = *p * total)
    int mViewIndex;                 // 0x74 [O]; [P] GetViewIndex (lw 0x74); [R] ctor = viewIndex; [U] render draws only
                                    //       for the current view
    int mCurrentInitiator;          // 0x78 [O] eTransitionInitiator; [P] GetTransitionInitiator (lw 0x78, bracketed);
                                    //       [R] ctor 0; [U] StartTransition = initiator, EndTransition 0
    int mRequestingDelete;          // 0x7C [O] bool (word; On Tour 0x74); [R] ctor 0; [U] EndTransition sets it while a
                                    //       grab is
                                    //       held; update/dtor release the grab (slot 60) and clear it
    int mRequestDeleteFrame;        // 0x80 [O]; [R] ctor 0; [U] EndTransition stores graphics slot 114 (frame count);
                                    //       update releases the grab 3 frames later

    // Methods bound to their retail symbols by asm labels. The cObjNode overrides (update, render) sit in
    // cTransitionMan_vtbl; the cScriptObjTransition overrides (OnStartObjectUse, OnEndObjectUse, IsTransitionPending,
    // GetViewIndex) in cTransitionMan_cScriptObjTransition_vtbl, with a this delta of -0x10.
    cTransitionMan(int bucket, int viewIndex) __asm__("cTransitionMan_cTransitionMan");
    virtual ~cTransitionMan();                                          // _$_14cTransitionMan
    virtual void update() __asm__("cTransitionMan_update");
    virtual void render() __asm__("cTransitionMan_render");
    virtual void OnStartObjectUse(int playerID) __asm__("cTransitionMan_OnStartObjectUse");
    virtual void OnEndObjectUse(int playerID) __asm__("cTransitionMan_OnEndObjectUse");
    virtual int IsTransitionPending() __asm__("cTransitionMan_IsTransitionPending");
    virtual int GetViewIndex() __asm__("cTransitionMan_GetViewIndex__FPv");
    void StartTransitionIn(int initiator, cTransitionObj* transitionIn, float inTime, float holdTime)
        __asm__("cTransitionMan_StartTransitionIn");
    int StartTransitionOut(eTransitionInitiator initiator, cTransitionObj* transition, float outTime)
        __asm__("cTransitionMan_StartTransitionOut");
    void StartTransitionScreenGrab(eTransitionInitiator initiator, cTransitionObj* transition, float transitionTime,
                                   float* externalTimePercentage)
        __asm__("cTransitionMan_StartTransitionScreenGrab");
    void EndTransition() __asm__("cTransitionMan_EndTransition");
    void PauseTransition(bool up) __asm__("cTransitionMan_PauseTransition");
    float GetTransitionTimeLeft() __asm__("cTransitionMan_GetTransitionTimeLeft");
    int IsTransitionActive() __asm__("cTransitionMan_IsTransitionActive");
    int IsWaitingForScreenGrab() __asm__("cTransitionMan_IsWaitingForScreenGrab");
    int GetTransitionInitiator() __asm__("cTransitionMan_GetTransitionInitiator");
    int IsUsingTexture() __asm__("cTransitionMan_IsUsingTexture");
    bool StartTransition(int initiator, cTransitionObj* transitionIn, cTransitionObj* transitionOut, float inTime,
                         float holdTime, float outTime, bool useScreenGrab, float* externalTimePercentage)
        __asm__("cTransitionMan_StartTransition");
};

CHECK_OFFSET(cTransitionMan, mNumPause, 0x40);
CHECK_OFFSET(cTransitionMan, mbPlayingTransition, 0x44);
CHECK_OFFSET(cTransitionMan, mfCurrentTime, 0x48);
CHECK_OFFSET(cTransitionMan, mTransitionIn, 0x4C);
CHECK_OFFSET(cTransitionMan, mTransitionOut, 0x50);
CHECK_OFFSET(cTransitionMan, mfInTime, 0x54);
CHECK_OFFSET(cTransitionMan, mfHoldTime, 0x58);
CHECK_OFFSET(cTransitionMan, mfOutTime, 0x5C);
CHECK_OFFSET(cTransitionMan, mUsingScreenGrab, 0x60);
CHECK_OFFSET(cTransitionMan, mRequestingScreenGrab, 0x64);
CHECK_OFFSET(cTransitionMan, mScreenGrabHandle, 0x68);
CHECK_OFFSET(cTransitionMan, mExternalTimePercentage, 0x70);
CHECK_OFFSET(cTransitionMan, mViewIndex, 0x74);
CHECK_OFFSET(cTransitionMan, mCurrentInitiator, 0x78);
CHECK_OFFSET(cTransitionMan, mRequestingDelete, 0x7C);
CHECK_OFFSET(cTransitionMan, mRequestDeleteFrame, 0x80);
CHECK_SIZE(cTransitionMan, 0x84);
RETAIL_VTABLE_ALIAS("_vt$14cTransitionMan", "cTransitionMan_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cTransitionMan$20cScriptObjTransition", "cTransitionMan_cScriptObjTransition_vtbl")

#endif /* VISUALFX_TRANSITIONMAN_H */
