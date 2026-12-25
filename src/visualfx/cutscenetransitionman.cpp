#include "common.h"
#include "ai/rider.h"
#include "animation/rideranimbase.h"
#include "bx/appman.h"
#include "ui/uithing.h"
#include "visualfx/transitionobj.h"
#include "visualfx/cutscenetransitionman.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "ai/rideranim.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", __22cCutSceneTransitionMani);
#ifdef SKIP_ASM
/**
 * Constructs the cut-scene transition manager as a render object.
 *
 * Runs the cObjNode constructor with @p bucket (the caller passes 3), clears mCurrentState and mNumPause, and calls
 * FindTVParameters(), which saves the graphics manager's current display settings and picks the ones to use during
 * a transition.
 *
 * @param bucket  the object bucket
 */
cCutSceneTransitionMan::cCutSceneTransitionMan(int bucket) : cObjNode(bucket)
{
    mCurrentState = kRegularMode;
    mNumPause = 0;
    FindTVParameters();
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", StartCutScene__22cCutSceneTransitionManf);
#ifdef SKIP_ASM
extern "C" void FindTVParameters__22cCutSceneTransitionMan(cCutSceneTransitionMan* self);

/**
 * Starts the transition into cut-scene mode over a given time.
 *
 * From state 0 it reads the TV parameters (cCutSceneTransitionMan::FindTVParameters) and starts from 0. In state 1
 * (already in cut-scene mode) it does nothing. A transition back out (state 2) is reversed and one already going in
 * (state 3) keeps its progress, both rescaled to @p dur. The state becomes 3.
 *
 * @param dur  transition length (On Tour time)
 */
void cCutSceneTransitionMan::StartCutScene(float dur)
{
    switch (mCurrentState) {
    case kRegularMode:
        FindTVParameters();
        mfLengthOfTime = dur;
        mfCurrentTime = 0.0f;
        break;
    case kCutSceneMode:
        return;
    case kTransitionToRegularMode: {
        float progress = mfCurrentTime / mfLengthOfTime;
        mfLengthOfTime = dur;
        mfCurrentTime = (1.0f - progress) * dur;
        break;
    }
    case kTransitionToCutSceneMode: {
        float progress = mfCurrentTime / mfLengthOfTime;
        mfLengthOfTime = dur;
        mfCurrentTime = progress * dur;
        break;
    }
    }
    mCurrentState = kTransitionToCutSceneMode;
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", EndCutScene__22cCutSceneTransitionManf);
#ifdef SKIP_ASM
/**
 * Starts the transition out of cut-scene mode over @p fadeTime.
 *
 * In state 0 (regular mode) it does nothing. From state 1 (cut-scene mode) it starts from 0; a transition already going
 * out (state 2) keeps its progress and one going in (state 3) is reversed, both rescaled to @p fadeTime. The elapsed
 * time is +0x14 and the length +0x18; the state (+0x10) becomes 2. tNISList::PlayNextScript calls it on the game's
 * CutSceneTransitionMan.
 *
 * @param fadeTime  transition length
 */
void cCutSceneTransitionMan::EndCutScene(float fadeTime)
{
    switch (mCurrentState) {
    case kRegularMode:
        return;
    case kCutSceneMode:
        mfLengthOfTime = fadeTime;
        mfCurrentTime = 0.0f;
        break;
    case kTransitionToRegularMode:
        mfCurrentTime = (mfCurrentTime / mfLengthOfTime) * fadeTime;
        mfLengthOfTime = fadeTime;
        break;
    case kTransitionToCutSceneMode:
        mfCurrentTime = (1.0f - mfCurrentTime / mfLengthOfTime) * fadeTime;
        mfLengthOfTime = fadeTime;
        break;
    }
    mCurrentState = kTransitionToRegularMode;
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", ForceToRegularMode__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
/**
 * Switches the screen straight back to regular (non cut-scene) mode.
 *
 * When the mode flag at +0x10 is set, clears it and passes the regular parameters at +0x20 to the graphics manager's
 * virtual slot 41.
 */
void cCutSceneTransitionMan::ForceToRegularMode()
{
    if (mCurrentState != 0) {
        mCurrentState = 0;
        cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
        obj->SetTVDisplayFormat1(mRegularTVFormat);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", ForceToCutSceneMode__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
/**
 * Switches the screen straight into cut-scene mode.
 *
 * Reads the TV parameters first if the mode flag at +0x10 is clear, sets the flag and passes the cut-scene parameters
 * at +0x34 to the graphics manager's virtual slot 41.
 */
void cCutSceneTransitionMan::ForceToCutSceneMode()
{
    if (mCurrentState == 0) {
        FindTVParameters();
    }
    cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
    mCurrentState = 1;
    obj->SetTVDisplayFormat1(mCutSceneTVFormat);
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", Pause__22cCutSceneTransitionManb);
#ifdef SKIP_ASM
/**
 * Counts a pause or resume request for the cut-scene transition.
 *
 * While a transition runs (state +0x10 is 2 or 3) it clears the pause count (+0x1C). Otherwise @p up increments the
 * count and a zero @p up decrements it when positive. tNISList::DoPause calls it with 1 and 0 on the game's
 * CutSceneTransitionMan.
 *
 * @param up  nonzero to pause, zero to resume
 */
void cCutSceneTransitionMan::Pause(bool up)
{
    int state = mCurrentState;
    if (state == kTransitionToRegularMode || state == kTransitionToCutSceneMode) {
        mNumPause = 0;
        return;
    }
    if (up) {
        mNumPause += 1;
        return;
    }
    if (mNumPause > 0) {
        mNumPause -= 1;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", update__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
/**
 * Blends the TV display format between regular and cut-scene mode.
 *
 * Only while not paused (+0x1C) and in state 2 (to regular) or 3 (to cut-scene): advances the time by 1 / the
 * app manager's TimerHz and, at the end, forces regular (cCutSceneTransitionMan::ForceToRegularMode) or cut-scene mode
 * (cCutSceneTransitionMan::ForceToCutSceneMode). Otherwise it lerps the four floats of the regular (+0x20) and cut-scene (+0x34) formats
 * and applies them through the graphics manager's virtual slot 41.
 */
void cCutSceneTransitionMan::update()
{
    if (mNumPause != 0)
        return;
    int mode = mCurrentState;
    if (mode != cCutSceneTransitionMan::kTransitionToRegularMode &&
        mode != cCutSceneTransitionMan::kTransitionToCutSceneMode)
        return;
    mfCurrentTime += 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    if (mfLengthOfTime < mfCurrentTime) {
        if (mode == cCutSceneTransitionMan::kTransitionToRegularMode)
            ForceToRegularMode();
        else
            ForceToCutSceneMode();
        return;
    }
    float k = mfCurrentTime / mfLengthOfTime;
    if (mode == cCutSceneTransitionMan::kTransitionToRegularMode)
        k = 1.0f - k;
    tTVDisplayFormat col;
    col.mDisplayFormat = mRegularTVFormat.mDisplayFormat;
    ((float*)&col.mfTVYOffset)[2] = ((float*)&mRegularTVFormat.mfTVYOffset)[2] + (((float*)&mCutSceneTVFormat.mfTVYOffset)[2] - ((float*)&mRegularTVFormat.mfTVYOffset)[2]) * k;
    ((float*)&col.mfTVYOffset)[3] = ((float*)&mRegularTVFormat.mfTVYOffset)[3] + (((float*)&mCutSceneTVFormat.mfTVYOffset)[3] - ((float*)&mRegularTVFormat.mfTVYOffset)[3]) * k;
    ((float*)&col.mfTVYOffset)[0] = ((float*)&mRegularTVFormat.mfTVYOffset)[0] + (((float*)&mCutSceneTVFormat.mfTVYOffset)[0] - ((float*)&mRegularTVFormat.mfTVYOffset)[0]) * k;
    ((float*)&col.mfTVYOffset)[1] = ((float*)&mRegularTVFormat.mfTVYOffset)[1] + (((float*)&mCutSceneTVFormat.mfTVYOffset)[1] - ((float*)&mRegularTVFormat.mfTVYOffset)[1]) * k;
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->SetTVDisplayFormat1(col);
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", FindTVParameters__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
/**
 * Saves the current TV display format and derives the cut-scene format from it.
 *
 * Reads the format from the graphics manager (virtual slot 42) into +0x20. GM_ANIMORPHIC gets the cut-scene format
 * (GM_ANIMORPHIC, y offset 0, y scale 1.0, aspect 0.75/0.63); any other gets (GM_WIDESCREEN, 0.125, 0.75, 0.75/0.63), a
 * letterbox.
 */
void cCutSceneTransitionMan::FindTVParameters()
{
    cCutSceneTransitionMan* transMan = this;
    cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
    transMan->mRegularTVFormat = *obj->GetTVDisplayFormat();
    float xAspectAngle = 0.75f;
    float yAspectAngle = 0.63f;
    if (transMan->mRegularTVFormat.mDisplayFormat == GM_ANIMORPHIC) {
        transMan->mCutSceneTVFormat.mfYAspectAdjust = yAspectAngle;
        transMan->mCutSceneTVFormat.mDisplayFormat = GM_ANIMORPHIC;
        transMan->mCutSceneTVFormat.mfTVYScale = 1.0f;
        transMan->mCutSceneTVFormat.mfXAspectAdjust = xAspectAngle;
        transMan->mCutSceneTVFormat.mfTVYOffset = 0.0f;
    } else {
        transMan->mCutSceneTVFormat.mDisplayFormat = GM_WIDESCREEN;
        transMan->mCutSceneTVFormat.mfTVYOffset = 0.125f;
        transMan->mCutSceneTVFormat.mfTVYScale = xAspectAngle;
        transMan->mCutSceneTVFormat.mfXAspectAdjust = xAspectAngle;
        transMan->mCutSceneTVFormat.mfYAspectAdjust = yAspectAngle;
    }
}
#endif
