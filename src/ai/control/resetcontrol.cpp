#include "common.h"
#include "pc_hook.h"
#include "be/beintoption.h"
#include "camera/camera.h"
#include "replay/playbackman.h"
#include "visualfx/transitionman.h"
#include "be/beintplayer.h"
#include "ai/controlcmd.h"
#include "ai/rideranim.h"
#include "ai/missionrider.h"
#include "visualfx/transitionobj.h"
#include "vtable.h"
#include "ai/computer.h"
#include "replay/frameptr.h"
#include "bx/math3d.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
void* operator new(unsigned int size, const char* name, int type, int headersize) __asm__("cMemMan_alloc");
struct cRider;
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", cResetControl_gainFocus);
#ifdef SKIP_ASM
extern "C" int cResetControl_shouldTransition(cResetControl* self);
void* cTransitionObj_cTransitionObj(void* self) __asm__("cTransitionObj_cTransitionObj__FPv");

// The white fades are built by hand: retail fills their colour after the allocation, straight into the
// constructor's argument (EA's inline tARGB(a, r, g, b), which our tARGB lacks).
static inline cFade_TObj* initFx_12F230(cFade_TObj* p, const tARGB& col)
{
#if RETAIL_VTABLES
    cTransitionObj_cTransitionObj(p);
    VPTR_AT(p, 0) = cFade_TObj_vtbl;
    p->mColour = col;
    return p;
#else
    return ::new (p) cFade_TObj(col);
#endif /* RETAIL_VTABLES */
}

/**
 * Enters the reset control: zeroes the fade progress, freezes the main animation and starts the white reset
 * fade on the rider's view.
 *
 * FadePercent and the main-channel sequence rate (+0x90) are cleared (stored as integer 0). When
 * cResetControl_shouldTransition() allows it, a running effect on the rider's view (cGame_getTransitionMan with
 * mViewIndex) is stopped (cTransitionMan_EndTransition), then two white cFade_TObj fades go to cTransitionMan_StartTransition (times 0.5, 0,
 * 0.5) with a pointer to FadePercent, which drives the fade.
 */
void cResetControl::gainFocus()
{
    PC_HOOK(track_reset_begin, static_cast<cRider*>(this)); // PC: an imported track's reset lead (pc/tracks)
    int* flag = (int*)&FadePercent;
    *flag = 0;
    mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 0;
    if (shouldTransition())
    {
        cTransitionMan* obj = (cTransitionMan*)SSXApp->Game->getTransitionMan(mViewIndex);
        if (obj->mbPlayingTransition)
            obj->EndTransition();
        cFade_TObj* firstFade = (cFade_TObj*)cTransitionObj::operator new(sizeof(cFade_TObj));
        tARGB ca;
        ca.A = 1.0f;
        ca.R = 1.0f;
        ca.G = 1.0f;
        ca.B = 1.0f;
        initFx_12F230(firstFade, ca);
        cFade_TObj* secondFade = (cFade_TObj*)cTransitionObj::operator new(sizeof(cFade_TObj));
        tARGB cb;
        cb.A = 1.0f;
        cb.R = 1.0f;
        cb.G = 1.0f;
        cb.B = 1.0f;
        initFx_12F230(secondFade, cb);
        obj->StartTransition(1, firstFade, secondFade, 0.5f, 0.0f, 0.5f, false, (float*)flag);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", cResetControl_update);
#ifdef SKIP_ASM
extern "C" t4Vector cPath_getPathHeading(void* self, float t);

/**
 * Advances the reset fade, moves the rider back onto the course halfway through, and hands over to natural
 * air at the end.
 *
 * FadePercent approaches 1 by mTimeScale * 0.025 per tick. On crossing 0.5 it picks a reset route
 * (cRider_switchToResetPath), places the rider along the path direction (cPath_getPathHeading, cRider_putAt with
 * kAID_AirCycle and 200 cm clearance, 1000 when cGameEvent (newRace.cGameEvent) is kGAMEEVENT_SUPERPIPE), calls
 * cRider_cleanupAfterPutAt() and takes boost through cRiderMetrix_evReset (which also counts the reset): 10% of the
 * boost meter (rider + 0x2F8) for an auto reset (IsAutoReset), 70% otherwise. At 1 it stops the view fade (when
 * shouldTransition), starts a new score takeoff (cRiderMetrix_evTakeoff), restores the main sequence rate to 1 and
 * requests CS_NaturalAir and MS_Air.
 *
 * @param cmd  the command (On Tour const tResetCmd&); not read here
 */
void cResetControl::update(const tResetCmd& cmd)
{
    float prevFadePercent = FadePercent;
    float step = mTimeScale * 0.025000002f;
    float n;
    if (prevFadePercent > step + 1.0f)
        n = prevFadePercent - step;
    else if (prevFadePercent < 1.0f - step)
        n = prevFadePercent + step;
    else
        n = 1.0f;
    FadePercent = n;
    if (prevFadePercent <= 0.5f && n > 0.5f)
    {
        float range = 200.0f;
        switchToResetPath();
        cRider* rider = this;
        const t4Vector& dir = cPath_getPathHeading(rider->AIPath, rider->PathParam);
        if (cBE::getBE()->getInterface(0) != 0 && cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_SUPERPIPE)
            range = 1000.0f;
        putAt(PathPos, (const float*)&dir, range, kAID_AirCycle);
        cleanupAfterPutAt(true);
        if (IsAutoReset != 0)
            flagEventBoostPowerUp(1, mMetrix->evReset(false));
        else
            flagEventBoostPowerUp(1, mMetrix->evReset(true));
    }
    if (FadePercent == 1.0f)
    {
        if (shouldTransition())
            SSXApp->Game->getTransitionMan(mViewIndex)->EndTransition();
        mMetrix->evTakeoff(false, false);
        mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 1.0f;
        PC_HOOK(track_reset_end, static_cast<cRider*>(this)); // PC: an imported track's reset start speed (pc/tracks)
        setControlState(CS_NaturalAir);
        setMotionState(MS_Air);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", cResetControl_shouldTransition);
#ifdef SKIP_ASM
/**
 * Tells whether the reset shows a screen transition, which is only for a local rider with a view.
 *
 * @return true when mIsLocal is set and mViewIndex >= 0, otherwise false
 */
bool cResetControl::shouldTransition()
{
    cRider* rider = this;
    return rider->mIsLocal != 0 && rider->mViewIndex >= 0;
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", cResetControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the reset control's 8-byte state (IsAutoReset, FadePercent) to a replay frame.
 *
 * Uses the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr)
 */
void cResetControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cResetControlState*>(this), 0x8);
}
#endif

//100%
INCLUDE_ASM("ai/control/resetcontrol", cResetControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the reset control's 8-byte state (IsAutoReset, FadePercent) back from a replay frame.
 *
 * Uses the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr)
 */
void cResetControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cResetControlState*>(this), 0x8);
}
#endif
