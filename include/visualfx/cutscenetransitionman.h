#ifndef VISUALFX_CUTSCENETRANSITIONMAN_H
#define VISUALFX_CUTSCENETRANSITIONMAN_H
#pragma interface

// cCutSceneTransitionMan: moves the picture's height between play and cut scenes, which have bars above and below.
// docs/classes/cutscenetransitionman.md says where the names and offsets come from.

#include "layout.h"
#include "vtable.h"
#include "object/objnode.h"
#include "render/ps2graphicsman.h"

struct cObjNode;

struct cCutSceneTransitionMan : public cObjNode {
    // mCurrentState's values.
    enum eCurrentState {
        kRegularMode = 0,
        kCutSceneMode = 1,
        kTransitionToRegularMode = 2,
        kTransitionToCutSceneMode = 3
    };

    int mCurrentState;                  // 0x10 eCurrentState
    float mfCurrentTime;                // 0x14
    float mfLengthOfTime;               // 0x18 of the change
    int mNumPause;                      // 0x1C the pauses that have not ended
    tTVDisplayFormat mRegularTVFormat;  // 0x20
    tTVDisplayFormat mCutSceneTVFormat; // 0x34

    cCutSceneTransitionMan(int bucket);
    void StartCutScene(float dur);
    void EndCutScene(float fadeTime);
    void ForceToRegularMode();
    void ForceToCutSceneMode();
    void Pause(bool up);
    void FindTVParameters();
    int GetCurrentState();
    virtual void update();
};

CHECK_OFFSET(cCutSceneTransitionMan, mCurrentState, 0x10);
CHECK_OFFSET(cCutSceneTransitionMan, mfCurrentTime, 0x14);
CHECK_OFFSET(cCutSceneTransitionMan, mfLengthOfTime, 0x18);
CHECK_OFFSET(cCutSceneTransitionMan, mNumPause, 0x1C);
CHECK_OFFSET(cCutSceneTransitionMan, mRegularTVFormat, 0x20);
CHECK_OFFSET(cCutSceneTransitionMan, mCutSceneTVFormat, 0x34);
CHECK_SIZE(cCutSceneTransitionMan, 0x48);
RETAIL_VTABLE_ALIAS("_vt$22cCutSceneTransitionMan", "cCutSceneTransitionMan_vtbl")

#endif /* VISUALFX_CUTSCENETRANSITIONMAN_H */
