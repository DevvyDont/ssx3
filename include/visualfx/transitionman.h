#ifndef VISUALFX_TRANSITIONMAN_H
#define VISUALFX_TRANSITIONMAN_H
#pragma interface

// cTransitionMan: the changes from one picture to another, one for each view. A cTransitionObj covers the picture and
// another uncovers it, or the last picture is grabbed and fades away. Scripts can have it (cScriptObjTransition).
// docs/classes/transitions.md says where the names and offsets come from.

#include "layout.h"
#include "vtable.h"
#include "object/objnode.h"
#include "scripter/scriptobjtransition.h"

struct cObjNode;
struct cScriptObjCameraManager;
struct cTransitionObj;

// Who started a transition (cTransitionMan::mCurrentInitiator).
enum eTransitionInitiator {
    eTransitionInitiator_Invalid = 0,
    eTransitionInitiator_Rider = 1,
    eTransitionInitiator_NIS = 2,
    eTransitionInitiator_Other = 3
};

// A grabbed screen texture. The graphics manager's
// slots 59 (create), 60 (release) and 61 take its address.
struct tScreenGrabHandle {
    char* mMemory;                  // 0x0
    int mTextureId;                 // 0x4

    enum { kNoScreenGrab = -1 };
    bool isHeld() const { return ~mTextureId != 0; }
};

CHECK_OFFSET(tScreenGrabHandle, mMemory, 0x0);
CHECK_OFFSET(tScreenGrabHandle, mTextureId, 0x4);
CHECK_SIZE(tScreenGrabHandle, 0x8);

struct cTransitionMan : public cObjNode, public cScriptObjTransition {
    int mNumPause;                  // 0x40 the pauses that have not ended
    int mbPlayingTransition;        // 0x44
    float mfCurrentTime;            // 0x48
    cTransitionObj* mTransitionIn;  // 0x4C
    cTransitionObj* mTransitionOut; // 0x50
    float mfInTime;                 // 0x54
    float mfHoldTime;               // 0x58
    float mfOutTime;                // 0x5C
    int mUsingScreenGrab;           // 0x60 what goes away is the last picture
    int mRequestingScreenGrab;      // 0x64 which is still to be grabbed
    tScreenGrabHandle mScreenGrabHandle; // 0x68
    float* mExternalTimePercentage; // 0x70 0 to 1, when another keeps the time
    int mViewIndex;                 // 0x74
    eTransitionInitiator mCurrentInitiator; // 0x78
    int mRequestingDelete;          // 0x7C the grab's memory is to be freed
    int mRequestDeleteFrame;        // 0x80 since this frame

    cTransitionMan(int bucket, int viewIndex);
    virtual ~cTransitionMan();
    virtual void update();
    virtual void render();
    virtual void OnStartObjectUse(int playerID);
    virtual void OnEndObjectUse(int playerID);
    virtual int IsTransitionPending();
    virtual int GetViewIndex();
    void StartTransitionIn(eTransitionInitiator initiator, cTransitionObj* transitionIn, float inTime, float holdTime);
    int StartTransitionOut(eTransitionInitiator initiator, cTransitionObj* transition, float outTime);
    void StartTransitionScreenGrab(eTransitionInitiator initiator, cTransitionObj* transition, float transitionTime,
                                   float* externalTimePercentage);
    void EndTransition();
    void PauseTransition(bool up);
    float GetTransitionTimeLeft();
    int IsTransitionActive();
    int IsWaitingForScreenGrab();
    int GetTransitionInitiator();
    int IsUsingTexture();
    bool StartTransition(eTransitionInitiator initiator, cTransitionObj* transitionIn, cTransitionObj* transitionOut,
                         float inTime, float holdTime, float outTime, bool useScreenGrab,
                         float* externalTimePercentage);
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
