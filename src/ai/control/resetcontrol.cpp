#include "common.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "path/aipath.h"
#include "pc_hook.h"
#include "replay/frameptr.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"

const float kResetFadeRate = 1.5f;              // the whole fade takes 1 / 1.5 seconds
const float kResetFadePoint = 0.5f;             // how far into it the rider is moved
const float kResetInitHeight = 200.0f;          // the rider drops in from here
const float kResetInitHeightHalfpipe = 1000.0f;

//100%
INCLUDE_ASM("ai/control/resetcontrol", gainFocus__13cResetControl13eControlState);
#ifdef SKIP_ASM
/** Freezes the rider and fades that rider's view to white and back. The transition moves with FadePercent. */
void cResetControl::gainFocus(eControlState prev)
{
    PC_HOOK(track_reset_begin, static_cast<cRider*>(this)); // PC: an imported track's reset lead (pc/tracks)
    float* pFadePercent = &FadePercent;
    *pFadePercent = 0.0f;
    mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 0.0f;
    if (shouldTransition()) {
        cTransitionMan* pTransitionMan = SSXApp->Game->getTransitionMan(mViewIndex);
        if (pTransitionMan->mbPlayingTransition)
            pTransitionMan->EndTransition();
        pTransitionMan->StartTransition(eTransitionInitiator_Rider, new cFade_TObj(tARGB(1.0f, 1.0f, 1.0f, 1.0f)),
                                        new cFade_TObj(tARGB(1.0f, 1.0f, 1.0f, 1.0f)), 0.5f, 0.0f, 0.5f, false,
                                        pFadePercent);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", update__13cResetControlRC9tResetCmd);
#ifdef SKIP_ASM
// cPath::getPathHeading; its declared result is a type of path/basepath.cpp's own.
extern "C" t4Vector getPathHeading__5cPathf(cPath* path, float param);

/** Puts the rider back on the course while the view is white, and lets go at the end of the fade. */
void cResetControl::update(const tResetCmd& cmd)
{
    float prevFadePercent = FadePercent;
    FadePercent = rateslide(FadePercent, 1.0f, mTimeScale * (kUpdateTime * kResetFadeRate));
    if (prevFadePercent <= kResetFadePoint && FadePercent > kResetFadePoint) {
        switchToResetPath();
        const t4Vector& pathDir = getPathHeading__5cPathf(AIPath, PathParam);
        float ResetHeight = kResetInitHeight;
        if (cBE::getBE()->getInterface(kInt_Newrace) &&
            cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_SUPERPIPE)
            ResetHeight = kResetInitHeightHalfpipe;
        putAt(PathPos, pathDir, ResetHeight, kAID_AirCycle);
        cleanupAfterPutAt(true);
        if (IsAutoReset)
            flagEventBoostPowerUp(1, mMetrix->evReset(false));
        else
            flagEventBoostPowerUp(1, mMetrix->evReset(true));
    }
    if (FadePercent == 1.0f) {
        if (shouldTransition())
            SSXApp->Game->getTransitionMan(mViewIndex)->EndTransition();
        mMetrix->evTakeoff(false, false);
        mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 1.0f;
        PC_HOOK(track_reset_end, static_cast<cRider*>(this)); // PC: an imported track's reset start speed (pc/tracks)
        setControlState(CS_NaturalAir);
        setMotionState(MS_Air);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", shouldTransition__13cResetControl);
#ifdef SKIP_ASM
bool cResetControl::shouldTransition()
{
    return mIsLocal && mViewIndex >= 0;
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", writeToReplayFrame__13cResetControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cResetControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cResetControlState*>(this), sizeof(cResetControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", readFromReplayFrame__13cResetControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cResetControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cResetControlState*>(this), sizeof(cResetControlState));
}
#endif
