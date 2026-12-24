#include "common.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beintoption.h"
#include "animation/rideranimbase.h"
#include "ai/focusbox.h"
#include "ai/rideranim.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "visualfx/splashfx.h"
#include "path/pathsys.h"
#include "bx/math3d.h"
#include "replay/frameptr.h"
#include "be/beintnewrace.h"
#include "be/beintaggression.h"
#include "be/beintbagt.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "replay/replay.h"
#include "worldpainter/worldpainterman.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "visualfx/visualeffectsman.h"

#ifdef SKIP_ASM
// g++'s names for ~cAngerFX and ~cDynamicSprayFX, which this destructor calls: retail's dtors are still views
// (visualfx/angerfx.cpp: no member for the +4 buffer yet; visualfx/boardwakefx.cpp: delete[] via cMemMan_free).
__asm__("_$_8cAngerFX = cAngerFX__cAngerFX");
__asm__("_$_15cDynamicSprayFX = cDynamicSprayFX__cDynamicSprayFX");
extern "C" void cRiderHandler_readFromReplayFrame(void* self, void* src);
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_cRiderHandler);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "replay/bxreplayframe.h"
#include "object/being.h"
#include "world/patchrecord.h"


/**
 * Constructs a rail-slide motion part: no spline yet (SplineID -1), centred on the rail, rail normal +Z.
 */
inline cRailslideMotion::cRailslideMotion()
{
    SplineID = tResourceID::Invalid();
    RailOffCenter = 0;
    RailNorm = t4vect_ZAxis;
}

/**
 * Constructs a gate control part in its first state, rocking in the gate (kGS_GateRock).
 */
inline cGateControl::cGateControl()
{
    GateState = kGS_GateRock;
}

/**
 * Constructs a rider's handler, a composite of 31 rider behaviour parts sharing one virtual cRider base.
 *
 * Compiler-generated g++ 2.95 code builds the cRider base and every part (motion, control and FX parts such as
 * cGroundMotion, cWipeoutMotion, cBoardTrailFX, cPunchFX, cCheatFX) and fixes up their vtables; the body then
 * points mRiderHandler at the object itself and starts in no motion state (MS_Num) and no control state (CS_Num).
 */
cRiderHandler::cRiderHandler()
{
    mRiderHandler = this;
    MotionState = MS_Num;
    ControlState = CS_Num;
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler__setMotionState);
#ifdef SKIP_ASM
/**
 * Switches the rider handler to a new motion state, notifying the old and new states.
 *
 * Calls loseMotionState(@p mstate), stores @p mstate in MotionState, then calls gainMotionState() with the previous
 * state.
 *
 * @param mstate  the new motion state
 */
void cRiderHandler::_setMotionState(int mstate)
{
    loseMotionState(mstate);
    int old = MotionState;
    MotionState = mstate;
    gainMotionState(old);
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_loseMotionState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Motion-state dispatch: the second argument is passed through to the handler.
extern "C" void cGroundMotion_loseFocus(void* self, int a1);
void cAirMotion_loseFocus_a1(void* motion, int a1) __asm__("cAirMotion_loseFocus__FPv");
void cWipeoutMotion_loseFocus_a1(void* motion, int a1) __asm__("cWipeoutMotion_loseFocus__FPv");
extern "C" void cRailslideMotion_loseFocus(void* motion, int a1);
extern "C" void cHandplantMotion_loseFocus(void* motion, int a1);

/**
 * Tells the current motion part (by MotionState) that it is losing focus, through its loseFocus function.
 *
 * Ground, air, wipeout, railslide and handplant have one; the static motion (MS_Static) and other values do nothing.
 *
 * @param a1  the motion state being switched to, passed on to loseFocus (On Tour next)
 */
void cRiderHandler::loseMotionState(int a1)
{
    switch (MotionState) {
    case MS_Ground:
        cGroundMotion_loseFocus(static_cast<cGroundMotion*>(this), a1);
        break;
    case MS_Air:
        cAirMotion_loseFocus_a1(static_cast<cAirMotion*>(this), a1);
        break;
    case MS_Wipeout:
        cWipeoutMotion_loseFocus_a1(static_cast<cWipeoutMotion*>(this), a1);
        break;
    case MS_Railslide:
        cRailslideMotion_loseFocus(static_cast<cRailslideMotion*>(this), a1);
        break;
    case MS_Handplant:
        cHandplantMotion_loseFocus(static_cast<cHandplantMotion*>(this), a1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_gainMotionState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cGroundMotion_gainFocus(void* self, int a1);
extern "C" void cRailslideMotion_gainFocus(void* motion, int a1);
extern "C" void cHandplantMotion_gainFocus(void* motion, int a1);

/**
 * Tells the new current motion part (by MotionState) that it has gained focus, through its gainFocus
 * function.
 *
 * Ground, air, wipeout, railslide and handplant have one; the static motion (MS_Static) and other values do nothing.
 *
 * @param prev  the motion state being left, passed on to gainFocus
 */
void cRiderHandler::gainMotionState(int prev)
{
    switch (MotionState) {
    case MS_Ground:
        cGroundMotion_gainFocus(static_cast<cGroundMotion*>(this), prev);
        break;
    case MS_Air:
        this->cAirMotion::gainFocus(prev);
        break;
    case MS_Wipeout:
        this->cWipeoutMotion::gainFocus(prev);
        break;
    case MS_Railslide:
        cRailslideMotion_gainFocus(static_cast<cRailslideMotion*>(this), prev);
        break;
    case MS_Handplant:
        cHandplantMotion_gainFocus(static_cast<cHandplantMotion*>(this), prev);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_stepMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Runs one step of the current motion part, chosen by MotionState (all six motions have a step function).
 */
void cRiderHandler::stepMotion()
{
    switch (MotionState) {
    case MS_Ground:
        this->cGroundMotion::step();
        break;
    case MS_Air:
        this->cAirMotion::step();
        break;
    case MS_Wipeout:
        this->cWipeoutMotion::step();
        break;
    case MS_Static:
        this->cStaticMotion::step();
        break;
    case MS_Railslide:
        this->cRailslideMotion::step();
        break;
    case MS_Handplant:
        this->cHandplantMotion::step();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_resolveMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Runs the resolve function of the current motion part, chosen by MotionState (all six motions have one).
 */
void cRiderHandler::resolveMotion()
{
    switch (MotionState) {
    case MS_Ground:
        this->cGroundMotion::resolve();
        break;
    case MS_Air:
        this->cAirMotion::resolve();
        break;
    case MS_Wipeout:
        this->cWipeoutMotion::resolve();
        break;
    case MS_Static:
        static_cast<cStaticMotion*>(this)->resolve();
        break;
    case MS_Railslide:
        this->cRailslideMotion::resolve();
        break;
    case MS_Handplant:
        static_cast<cHandplantMotion*>(this)->resolve();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler__setControlState);
#ifdef SKIP_ASM
/**
 * Switches the rider handler to a new control state, telling the old and the new control part.
 *
 * Calls loseControlState(@p cstate) (so the old part learns the next state), stores @p cstate in ControlState, then
 * calls gainControlState() with the previous state.
 *
 * @param cstate  the new control state (eControlState)
 */
void cRiderHandler::_setControlState(int cstate)
{
    loseControlState(cstate);
    int old = ControlState;
    ControlState = cstate;
    gainControlState(old);
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_loseControlState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cBoardPressControl_loseFocus(void* m, int a1);
void cPrewindControl_loseFocus_a1(void* m, int a1) __asm__("cPrewindControl_loseFocus__FPv");
extern "C" void cSpinControl_loseFocus(void* m, int a1);
extern "C" void cRailslideControl_loseFocus(void* m, int a1);
extern "C" void cWipeoutControl_loseFocus(void* m, int a1);
extern "C" void cHandplantControl_loseFocus(void* m, int a1);

/**
 * Tells the current control part (by ControlState) that it is losing focus, through its loseFocus function.
 *
 * Only cruise, board press, prewind, natural air, spin, railslide, wipeout and handplant have one; bump,
 * gate, reset, finish line, uber grind and void do nothing.
 *
 * @param a1  the control state being switched to, passed on to loseFocus (On Tour next)
 */
// Controller-state dispatch: the second argument is passed through to the handler.
void cRiderHandler::loseControlState(int a1)
{
    switch (ControlState) {
    case CS_Cruise:
        this->cCruiseControl::loseFocus(a1);
        break;
    case CS_BoardPress:
        cBoardPressControl_loseFocus(static_cast<cBoardPressControl*>(this), a1);
        break;
    case CS_Prewind:
        cPrewindControl_loseFocus_a1(static_cast<cPrewindControl*>(this), a1);
        break;
    case CS_NaturalAir:
        this->cNaturalAirControl::loseFocus(a1);
        break;
    case CS_Spin:
        cSpinControl_loseFocus(static_cast<cSpinControl*>(this), a1);
        break;
    case CS_Railslide:
        cRailslideControl_loseFocus(static_cast<cRailslideControl*>(this), a1);
        break;
    case CS_Wipeout:
        cWipeoutControl_loseFocus(static_cast<cWipeoutControl*>(this), a1);
        break;
    case CS_Handplant:
        cHandplantControl_loseFocus(static_cast<cHandplantControl*>(this), a1);
        break;
    case CS_Bump: case CS_Gate: case CS_Reset: case CS_FinishLine: case CS_UberGrind: case CS_Void:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_gainControlState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cPrewindControl_gainFocus(void* p, int a1);
extern "C" void cNaturalAirControl_gainFocus(void* p, int a1);
extern "C" void cSpinControl_gainFocus(void* p, int a1);
extern "C" void cGateControl_gainFocus(void* p, int a1);
extern "C" void cRailslideControl_gainFocus(void* p, int a1);
extern "C" void cWipeoutControl_gainFocus(void* p, int a1);
extern "C" void cResetControl_gainFocus(void* p, int a1);
extern "C" void cFinishLineControl_gainFocus(void* p, int a1);
extern "C" void cHandplantControl_gainFocus(void* p, int a1);
extern "C" void cUberGrindControl_gainFocus(void* p, int a1);
/**
 * Tells the new current control part (by ControlState) that it has gained focus, through its gainFocus
 * function.
 *
 * Every control state but bump (CS_Bump) and void (CS_Void) has one.
 *
 * @param prev  the control state being left, passed on to gainFocus
 */
// Forwards to the handler for the AI's current state.
void cRiderHandler::gainControlState(int prev)
{
    switch (ControlState) {
    case CS_Cruise:
        static_cast<cCruiseControl*>(this)->gainFocus();
        break;
    case CS_BoardPress:
        static_cast<cBoardPressControl*>(this)->gainFocus();
        break;
    case CS_Prewind:
        cPrewindControl_gainFocus(static_cast<cPrewindControl*>(this), prev);
        break;
    case CS_NaturalAir:
        cNaturalAirControl_gainFocus(static_cast<cNaturalAirControl*>(this), prev);
        break;
    case CS_Spin:
        cSpinControl_gainFocus(static_cast<cSpinControl*>(this), prev);
        break;
    case CS_Gate:
        cGateControl_gainFocus(static_cast<cGateControl*>(this), prev);
        break;
    case CS_Railslide:
        cRailslideControl_gainFocus(static_cast<cRailslideControl*>(this), prev);
        break;
    case CS_Wipeout:
        cWipeoutControl_gainFocus(static_cast<cWipeoutControl*>(this), prev);
        break;
    case CS_Reset:
        cResetControl_gainFocus(static_cast<cResetControl*>(this), prev);
        break;
    case CS_FinishLine:
        cFinishLineControl_gainFocus(static_cast<cFinishLineControl*>(this), prev);
        break;
    case CS_Handplant:
        cHandplantControl_gainFocus(static_cast<cHandplantControl*>(this), prev);
        break;
    case CS_UberGrind:
        cUberGrindControl_gainFocus(static_cast<cUberGrindControl*>(this), prev);
        break;
    case CS_Bump:
    case CS_Void:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_updateControl);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Feeds this frame's control command to the current control part (by ControlState) through its update
 * function.
 *
 * States CS_Cruise .. CS_UberGrind each have one; the void state (CS_Void) does nothing.
 *
 * @param cmd  the control command (On Tour const tControlCmd&), passed on to the part's update
 */
// Forwards to the second handler for the AI's current state.
void cRiderHandler::updateControl(const tControlCmd& cmd)
{
    switch (ControlState) {
    case CS_Cruise:
        this->cCruiseControl::update(cmd.CruiseCmd);
        break;
    case CS_BoardPress:
        this->cBoardPressControl::update(cmd.BoardPressCmd);
        break;
    case CS_Prewind:
        this->cPrewindControl::update(cmd.PrewindCmd);
        break;
    case CS_Bump:
        this->cBumpControl::update(cmd.BumpCmd);
        break;
    case CS_NaturalAir:
        this->cNaturalAirControl::update(cmd.NaturalAirCmd);
        break;
    case CS_Spin:
        this->cSpinControl::update(cmd.SpinCmd);
        break;
    case CS_Gate:
        this->cGateControl::update(cmd.GateCmd);
        break;
    case CS_Railslide:
        this->cRailslideControl::update(cmd.RailslideCmd);
        break;
    case CS_Wipeout:
        this->cWipeoutControl::update(cmd.WipeoutCmd);
        break;
    case CS_Reset:
        this->cResetControl::update(cmd.ResetCmd);
        break;
    case CS_FinishLine:
        this->cFinishLineControl::update(cmd.FinishLineCmd);
        break;
    case CS_Handplant:
        this->cHandplantControl::update(cmd.HandplantCmd);
        break;
    case CS_UberGrind:
        this->cUberGrindControl::update(cmd.UberGrindCmd);
        break;
    case CS_Void:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler__getMotionStateName);
#ifdef SKIP_ASM
extern char str_Invalid[];

/**
 * Returns the name of the current motion state, "Ground" to "Handplant", for debug display.
 *
 * The bound check accepts 0-6 but the table cRiderHandler::motionStateNames has six entries, so MS_Num (6, the
 * constructor's initial value) reads the next data word as a string pointer.
 *
 * @return the state's name, or " -- Invalid -- " for a state above 6
 */
const char* cRiderHandler::_getMotionStateName()
{
    unsigned int state = (unsigned int)MotionState;
    if (state >= 7U) {
        return str_Invalid;
    }
    return cRiderHandler::motionStateNames[state];
}
#endif
//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler__getControlStateName);
#ifdef SKIP_ASM
/**
 * Returns the name of the current control state, "Cruise" to "Void", for debug display.
 *
 * The bound check accepts 0-14 but the table ControlStateNames has 14 entries, so CS_Num (14, the constructor's
 * initial value) reads the next data word as a string pointer.
 *
 * @return the state's name, or " -- Invalid -- " for a state above 14
 */
const char* cRiderHandler::_getControlStateName() const
{
    unsigned int state = (unsigned int)ControlState;
    if (state >= 15U) {
        return str_Invalid;
    }
    return ControlStateNames[state];
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_resetRiderFX);
#ifdef SKIP_ASM
/**
 * Resets all of the rider's visual FX parts, the world painter and the splash manager of the rider's view.
 *
 * Calls the reset entry of each of the 11 FX parts (BoardWake to Cheat; for most parts the function named
 * readFromReplayFrame, called without a stream), then cWorldPainterMan_reset() and, when the rider has a view
 * (mViewIndex >= 0), virtual slot 14 of cGame::SplashManager[mViewIndex].
 */
void cRiderHandler::resetRiderFX()
{
    this->cBoardWakeFX::reset();
    this->cBoardSparkFX::reset();
    this->cBoardTrailFX::reset();
    this->cSpeedBoostFX::reset();
    static_cast<cTrickBoostFX*>(this)->reset();
    this->cAirStreamerFX::reset();
    clearViewState();
    this->cPlayerIndicatorFX::reset();
    this->cDynamicSprayFX::reset();
    this->cPunchFX::reset();
    static_cast<cCheatFX*>(this)->reset();
    cWorldPainterMan::reset();
    int id = this->mViewIndex;
    if (id >= 0)
    {
        cSplashManager* obj = (cSplashManager*)SSXApp->Game->getSplashManager(id);
        if (((char*)obj) != 0)
        {
            obj->reset();
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_updateRiderFX);
#ifdef SKIP_ASM
/**
 * Updates the rider's player lights and all 11 visual FX parts for this frame.
 *
 * Skipped for computer riders while the "Disable AI Visual FX" debug option (cRenderToggles::m_DisableAIVisualFX) is
 * on. The lights (PlayerLights, +0xD30) are reset first by cPlayerLights_Clear. On Tour's version takes an
 * a_bIsLocalHuman flag that this one lacks.
 */
void cRiderHandler::updateRiderFX()
{
    if (cRenderToggles::m_DisableAIVisualFX != 0) {
        if (isComputer())
            return;
    }
    Clear();
    this->cBoardWakeFX::update();
    cBoardSparkFX::update();
    cBoardTrailFX::update();
    this->cSpeedBoostFX::update();
    this->cTrickBoostFX::update();
    this->cAirStreamerFX::update();
    cAngerFX::update();
    this->cPlayerIndicatorFX::update();
    cDynamicSprayFX::update();
    this->cPunchFX::update();
    this->cCheatFX::update();
}
#endif
//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_renderRiderFX);
#ifdef SKIP_ASM
/**
 * Draws all 11 of the rider's visual FX parts.
 *
 * Skipped for computer riders while the "Disable AI Visual FX" debug option (cRenderToggles::m_DisableAIVisualFX) is
 * on.
 */
void cRiderHandler::renderRiderFX()
{
    if (cRenderToggles::m_DisableAIVisualFX != 0) {
        if (isComputer())
            return;
    }
    this->cBoardWakeFX::render();
    this->cBoardSparkFX::render();
    this->cBoardTrailFX::render();
    this->cSpeedBoostFX::render();
    this->cTrickBoostFX::render();
    this->cAirStreamerFX::render();
    cAngerFX::render();
    this->cPlayerIndicatorFX::render();
    this->cDynamicSprayFX::render();
    this->cPunchFX::render();
    static_cast<cCheatFX*>(this)->render();
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_recordSprayBurst__FPv);
#ifdef SKIP_ASM
// PORT: prototype mismatch. The project names this cRiderHandler_recordSprayBurst__FPv (one
// void* param), but every caller passes (self, vecA, vecB, int, float) and the

/**
 * Spawns the rider handler's landing / impact effect: forwards to cDynamicSprayFX_recordBurst on the effect at self + 0xB40.
 *
 * Callers pass the cRiderHandler as self; the extra 0 flag is inserted before @p x.
 *
 * @param pos  the contact position
 * @param dir  the contact normal
 * @param surfaceType  the surface type
 * @param x  the impact speed
 */
void cRiderHandler::recordSprayBurst(const void* pos, const void* dir, int surfaceType, float x)
{
    recordBurst((t4Vector*)pos, (t4Vector*)dir, surfaceType, 0, x);
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the rider's state into one replay frame: the cRider, its helpers, every stateful part and its paths.
 *
 * In order: the first 0x6C0 bytes of the cRider; the rider anim, anim model, air predictor and metrix; the
 * line and wall hints (each the m_RID of the hint's patch, or -1, then the hint's 16 bytes); MotionState and
 * ControlState; each motion and control part that has state, and cCheatFX; 0x20 bytes each of mAIPathHint and
 * mTrackPathHint; and the IDs of the two paths (TrackPath and AIPath).
 *
 * @param data  the replay stream (On Tour cReplayFramePtr*), written through its virtual Write
 */
void cRiderHandler::writeToReplayFrame(cReplayFramePtr* data)
{
    cReplayFramePtr* st = data;
    st->write((const char*)static_cast<cRider*>(this), 1728);
    this->cGroundMotion::mRiderAnim->writeToReplayFrame(data);
    this->cGroundMotion::mAnimModel->writeToReplayFrame(data);
    this->cGroundMotion::mAirPredictor->writeToReplayFrame(data);
    this->cGroundMotion::mMetrix->writeToReplayFrame(data);
    unsigned int id0 = 0xFFFFFFFF;
    // The hint pointer, its mPatch and the patch's m_RID are read through plain pointers: direct member reads move
    // the rider load above the id0 store.
    tIntHint** lineHint = &this->cGroundMotion::mLineHint;
    const tPatchRecord** linePatch = &(*lineHint)->mPatch;
    const tPatchRecord* line = *linePatch;
    if (line != 0) {
        const unsigned int* lineId = &line->m_RID;
        id0 = *lineId;
    }
    st->write((const char*)&id0, 4);
    st->write((const char*)this->cGroundMotion::mLineHint, 0x10);
    unsigned int id1 = 0xFFFFFFFF;
    tIntHint** wallHint = &this->cGroundMotion::mWallHint;
    const tPatchRecord** wallPatch = &(*wallHint)->mPatch;
    const tPatchRecord* wall = *wallPatch;
    if (wall != 0) {
        const unsigned int* wallId = &wall->m_RID;
        id1 = *wallId;
    }
    st->write((const char*)&id1, 4);
    st->write((const char*)this->cGroundMotion::mWallHint, 0x10);
    st->write((const char*)&MotionState, 4);
    st->write((const char*)&ControlState, 4);
    this->cGroundMotion::writeToReplayFrame(data);
    this->cAirMotion::writeToReplayFrame(data);
    this->cWipeoutMotion::writeToReplayFrame(data);
    this->cRailslideMotion::writeToReplayFrame(data);
    this->cHandplantMotion::writeToReplayFrame(data);
    this->cBoardPressControl::writeToReplayFrame(data);
    this->cNaturalAirControl::writeToReplayFrame(data);
    this->cSpinControl::writeToReplayFrame(data);
    this->cGateControl::writeToReplayFrame(data);
    this->cRailslideControl::writeToReplayFrame(data);
    this->cWipeoutControl::writeToReplayFrame(data);
    this->cResetControl::writeToReplayFrame(data);
    this->cFinishLineControl::writeToReplayFrame(data);
    this->cHandplantControl::writeToReplayFrame(data);
    this->cUberGrindControl::writeToReplayFrame(data);
    this->cCheatFX::writeToReplayFrame(data);
    st->write((const char*)this->cGroundMotion::mAIPathHint, 0x20);
    st->write((const char*)this->cGroundMotion::mTrackPathHint, 0x20);
    int ids[2];
    ids[0] = ((cPathSys*)gPaths)->getTrackPathIndex(this->cGroundMotion::TrackPath);
    ids[1] = ((cPathSys*)gPaths)->getAIPathIndex(this->cGroundMotion::AIPath);
    PC_HOOK(marathon_replay_paths, this, ids, 1); // PC: a Marathon rider's own path system's (pc/net/marathon.cpp)
    st->write((const char*)ids, 8);
}
#endif

//100%
INCLUDE_ASM("ai/riderhandler", cRiderHandler_readFromReplayFrame);
#ifdef SKIP_ASM
#include "world/worldcache.h"


static inline tPatchRecord* idxToPatch(unsigned int i)
{
    return (tPatchRecord*)(i << 2);
}

// A cache tag's record: the tag keeps its address >> 2 (0 = not loaded).
static inline tPatchRecord* tagToPatch(unsigned int memLoc)
{
    if (memLoc == 0) {
        return 0;
    }
    return idxToPatch(memLoc);
}

// A saved resource id: EA's local starts as tResourceID::Invalid() (retail stores -1 before reading it).
struct tSavedResourceID : public tResourceID {
    tSavedResourceID() : tResourceID(0xFFFFFFFF) {}
};

// The patch record that resource id @p id names, or 0 when its section is not loaded or its slot is empty: a section's
// cache table keeps each patch (type 1) as its address >> 2 (EA's inline world-cache lookup).
static inline tPatchRecord* getPatchRecord(tResourceID& id)
{
    cWorldCacheTable* table = cWorld_m_pTheWorld->m_pWorldCache->m_pSectionCacheTable[id.m_uiRID & 0xFF];
    if (table == 0) {
        return 0;
    }
    return tagToPatch(table->m_pCacheTable[1].m_pDataTag[id.m_uiRID >> 8].m_bfuiMemLoc);
}


/**
 * Restores the rider from one replay frame, reading back what cRiderHandler_writeToReplayFrame() wrote.
 *
 * Turns the saved world-object IDs back into hint patches (through the world cache) and the path IDs into
 * TrackPath and AIPath, resets the FX parts (all but the dynamic spray, which resetRiderFX() does
 * reset) and reads cCheatFX. It then copies mPosition into the focus box when there is one, updates the rider
 * anim (cRiderAnimBase_setupAnimation), rebuilds the skeleton matrices and refreshes the body spheres (cRider_updateCollideInfo).
 *
 * @param data  the replay stream (On Tour cReplayFramePtr*), read through its virtual Read
 */
void cRiderHandler::readFromReplayFrame(cReplayFramePtr* data)
{
    cReplayFramePtr* st = data;
    st->read((char*)static_cast<cRider*>(this), 1728);
    this->cGroundMotion::mRiderAnim->readFromReplayFrame(data);
    this->cGroundMotion::mAnimModel->readFromReplayFrame(data);
    this->cGroundMotion::mAirPredictor->readFromReplayFrame(data);
    this->cGroundMotion::mMetrix->readFromReplayFrame(data);
    int ids[2];
    tSavedResourceID lineId;
    st->read((char*)&lineId, 4);
    st->read((char*)this->cGroundMotion::mLineHint, 0x10);
    if (~lineId.m_uiRID != 0) {
        this->cGroundMotion::mLineHint->mPatch = getPatchRecord(lineId);
    }
    tSavedResourceID wallId;
    st->read((char*)&wallId, 4);
    st->read((char*)this->cGroundMotion::mWallHint, 0x10);
    if (~wallId.m_uiRID != 0) {
        this->cGroundMotion::mWallHint->mPatch = getPatchRecord(wallId);
    }
    st->read((char*)&MotionState, 4);
    st->read((char*)&ControlState, 4);
    cGroundMotion::readFromReplayFrame(data);
    this->cAirMotion::readFromReplayFrame(data);
    this->cWipeoutMotion::readFromReplayFrame(data);
    this->cRailslideMotion::readFromReplayFrame(data);
    this->cHandplantMotion::readFromReplayFrame(data);
    this->cBoardPressControl::readFromReplayFrame(data);
    this->cNaturalAirControl::readFromReplayFrame(data);
    this->cSpinControl::readFromReplayFrame(data);
    this->cGateControl::readFromReplayFrame(data);
    this->cRailslideControl::readFromReplayFrame(data);
    this->cWipeoutControl::readFromReplayFrame(data);
    this->cResetControl::readFromReplayFrame(data);
    this->cFinishLineControl::readFromReplayFrame(data);
    this->cHandplantControl::readFromReplayFrame(data);
    this->cUberGrindControl::readFromReplayFrame(data);
    this->cBoardWakeFX::reset();
    this->cBoardSparkFX::reset();
    this->cBoardTrailFX::reset();
    this->cSpeedBoostFX::reset();
    static_cast<cTrickBoostFX*>(this)->reset();
    this->cAirStreamerFX::reset();
    clearViewState();
    this->cPlayerIndicatorFX::reset();
    this->cPunchFX::reset();
    this->cCheatFX::readFromReplayFrame(data);
    st->read((char*)this->cGroundMotion::mAIPathHint, 0x20);
    st->read((char*)this->cGroundMotion::mTrackPathHint, 0x20);
    st->read((char*)ids, 8);
    this->cGroundMotion::TrackPath = (cTrackPath*)((cPathSys*)gPaths)->getTrackPath(ids[0]);
    this->cGroundMotion::AIPath = (cAIPath*)((cPathSys*)gPaths)->getAIPath(ids[1]);
    PC_HOOK(marathon_replay_paths, this, ids, 0); // PC: a Marathon rider's own path system's (pc/net/marathon.cpp)
    cFocusBox* focusBox = this->cGroundMotion::mFocusBox;
    if (focusBox != 0) {
        focusBox->Position = this->cGroundMotion::mPosition;
    }
    this->cGroundMotion::mRiderAnim->setupAnimation(0);
    this->cGroundMotion::mAnimModel->buildSkelMatrices();
    updateCollideInfo();
}
#endif
