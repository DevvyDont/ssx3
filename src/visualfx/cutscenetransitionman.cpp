#include "common.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "render/ps2graphicsman.h"
#include "visualfx/cutscenetransitionman.h"

// The bars above and below the picture of a cut scene, and the way in and out of them. The picture they are for has
// 3 : 4 of the height; on a wide TV (GM_ANIMORPHIC) it has all of it.

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", __22cCutSceneTransitionMani);
#ifdef SKIP_ASM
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
void cCutSceneTransitionMan::EndCutScene(float dur)
{
    switch (mCurrentState) {
    case kRegularMode:
        return;
    case kCutSceneMode:
        mfLengthOfTime = dur;
        mfCurrentTime = 0.0f;
        break;
    case kTransitionToRegularMode:
        mfCurrentTime = (mfCurrentTime / mfLengthOfTime) * dur;
        mfLengthOfTime = dur;
        break;
    case kTransitionToCutSceneMode:
        mfCurrentTime = (1.0f - mfCurrentTime / mfLengthOfTime) * dur;
        mfLengthOfTime = dur;
        break;
    }
    mCurrentState = kTransitionToRegularMode;
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", ForceToRegularMode__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
void cCutSceneTransitionMan::ForceToRegularMode()
{
    if (mCurrentState != kRegularMode) {
        mCurrentState = kRegularMode;
        cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat1(mRegularTVFormat);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", ForceToCutSceneMode__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
void cCutSceneTransitionMan::ForceToCutSceneMode()
{
    if (mCurrentState == kRegularMode) {
        FindTVParameters();
    }
    mCurrentState = kCutSceneMode;
    cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat1(mCutSceneTVFormat);
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", Pause__22cCutSceneTransitionManb);
#ifdef SKIP_ASM
void cCutSceneTransitionMan::Pause(bool pause)
{
    int state = mCurrentState;
    if (state == kTransitionToRegularMode || state == kTransitionToCutSceneMode) {
        mNumPause = 0;
        return;
    }
    if (pause) {
        mNumPause++;
        return;
    }
    if (mNumPause > 0) {
        mNumPause--;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", update__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
void cCutSceneTransitionMan::update()
{
    if (mNumPause != 0)
        return;
    int mode = mCurrentState;
    if (mode != kTransitionToRegularMode &&
        mode != kTransitionToCutSceneMode)
        return;
    mfCurrentTime += 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    if (mfLengthOfTime < mfCurrentTime) {
        if (mode == kTransitionToRegularMode)
            ForceToRegularMode();
        else
            ForceToCutSceneMode();
        return;
    }
    float amount = mfCurrentTime / mfLengthOfTime;
    if (mode == kTransitionToRegularMode)
        amount = 1.0f - amount;
    tTVDisplayFormat format;
    format.mDisplayFormat = mRegularTVFormat.mDisplayFormat;
    format.mfXAspectAdjust = interpolate(mRegularTVFormat.mfXAspectAdjust, mCutSceneTVFormat.mfXAspectAdjust, amount);
    format.mfYAspectAdjust = interpolate(mRegularTVFormat.mfYAspectAdjust, mCutSceneTVFormat.mfYAspectAdjust, amount);
    format.mfTVYOffset = interpolate(mRegularTVFormat.mfTVYOffset, mCutSceneTVFormat.mfTVYOffset, amount);
    format.mfTVYScale = interpolate(mRegularTVFormat.mfTVYScale, mCutSceneTVFormat.mfTVYScale, amount);
    cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat1(format);
}
#endif

//100%
INCLUDE_ASM("visualfx/cutscenetransitionman", FindTVParameters__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
void cCutSceneTransitionMan::FindTVParameters()
{
    mRegularTVFormat = *cGraphicsMan_TheGraphicsMan->GetTVDisplayFormat();
    float xAspectAdjust = 0.75f;
    float yAspectAdjust = 0.63f;
    if (mRegularTVFormat.mDisplayFormat == GM_ANIMORPHIC) {
        mCutSceneTVFormat.mfYAspectAdjust = yAspectAdjust;
        mCutSceneTVFormat.mDisplayFormat = GM_ANIMORPHIC;
        mCutSceneTVFormat.mfTVYScale = 1.0f;
        mCutSceneTVFormat.mfXAspectAdjust = xAspectAdjust;
        mCutSceneTVFormat.mfTVYOffset = 0.0f;
    } else {
        mCutSceneTVFormat.mDisplayFormat = GM_WIDESCREEN;
        mCutSceneTVFormat.mfTVYOffset = 0.125f;
        mCutSceneTVFormat.mfTVYScale = xAspectAdjust;
        mCutSceneTVFormat.mfXAspectAdjust = xAspectAdjust;
        mCutSceneTVFormat.mfYAspectAdjust = yAspectAdjust;
    }
}
#endif
