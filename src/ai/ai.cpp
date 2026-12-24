#include "common.h"
#include "pc_hook.h"
#include "vu0.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "camera/camera.h"
#include "main/gamemode.h"
#include "ai/ridermetrix.h"
#include "replay/playbackman.h"
#include "visualfx/transitionman.h"
#include "be/beintplayer.h"
#include "path/pathsys.h"
#include "ai/rideranim.h"
#include "ai/missionrider.h"
#include "visualfx/transitionobj.h"
#include "animation/animdatabase.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "replay/frameptr.h"
#include "bx/math3d.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "ai/ai.h"
#include "ai/focusbox.h"
#include "ai/dangerman.h"
#include "input/input.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "input/padcache.h"
#include "animation/adfdatasource.h"
#include "placementnew.h"
#include "animation/gameanimmap.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "main/inputsync.h"
#include "path/aipath.h"
#include "path/basepath.h"
#include "path/trackpath.h"
#include "replay/replay.h"
#include "visualfx/renderstateman.h"
#include "wscript/wscriptman.h"
#include "be/bedbprofile.h"
#include "bx/bxutil.h"
#include "main/ssxappdtor.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

//100%
INCLUDE_ASM("ai/ai", cAI_cAI);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

/**
 * Constructs the AI manager: its state handlers, its focus and danger managers and a cleared race rank type.
 *
 * The seven state handlers (GameInit .. Shutdown) are members built in place. The "FocusMan" block (0x8E0) is built
 * inline (cFocusMan's constructor: NumBoxes 0, LastUpdateTick -1, IsEven 1, NumFocusInstances 0); DangerMan is a
 * new cDangerMan in a "DangerMan" block (0xB60), owned by this AI.
 */
cAI::cAI()
{
    cFocusMan** slot = &FocusMan;
    *slot = new ("FocusMan", 0, 0) cFocusMan;
    DangerMan = new ("DangerMan", 0, 0) cDangerMan(this);
    RaceRankType = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ai", _$_3cAI);
#ifdef SKIP_ASM
/**
 * Destroys the AI manager: shuts it down and frees its focus and danger managers (their destructors are not run).
 */
cAI::~cAI()
{
    shutdown();
    delete FocusMan;
    delete DangerMan;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_init);
#ifdef SKIP_ASM
// PORT: cAI_loadAnims is defined (void) in this unit, but this caller passes self in $a0; bound by asm label.
void cAI_loadAnims_self(void* self) __asm__("cAI_loadAnims");

/**
 * Initialises the AI manager for a new event: clears its state, counts and rider tables, then sets up the players.
 *
 * Resets FocusMan (cFocusMan_reset) and DangerMan (cDangerMan_Reset); zeroes IsAIReadyToRace, ComputerRidersActive,
 * MissionRidersActive, the rider / player / computer / actor / mission-rider counts, CountdownTicksLeft,
 * CurrentAIStateHandler and CurrentAIState; sets the AI state to 1 (GameInit) and clears Riders[6],
 * MissionRiders[1] and Computers[5]. Then loads the AI anims, calls the virtual InitPlayers,
 * cAI_commonInit(self, 1) and clears PodiumActorList[2].
 */
void cAI::init()
{
    int i;
    FocusMan->reset();
    DangerMan->Reset();
    IsAIReadyToRace = 0;
    ComputerRidersActive = 0;
    MissionRidersActive = 0;
    NumberOfRidersAllocated = 0;
    NumberOfPlayersAllocated = 0;
    NumberOfComputersAllocated = 0;
    NumberOfActorsAllocated = 0;
    NumberOfMissionRidersLoaded = 0;
    CountdownTicksLeft = 0;
    CurrentAIStateHandler = 0;
    CurrentAIState = 0;
    setAIState(AIS_GameInit);
    for (i = 0; i < 6; i++) Riders[i] = 0;
    for (i = 0; i < 1; i++) MissionRiders[i] = 0;
    for (i = 0; i < 5; i++) Computers[i] = 0;
    cAI_loadAnims_self(this);
    InitPlayers();
    commonInit(true);
    for (i = 0; i < 2; i++) PodiumActorList[i] = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initAIRiders);
#ifdef SKIP_ASM
extern "C" void cAI_purgeMissionRiders(cAI*);
extern "C" void cAI_initComputerRiders(cAI*);

/**
 * Rebuilds the AI rider set: clears the required actor count, purges loaded mission riders and creates the
 * computer riders.
 *
 * Sets NumberOfActorsRequired to 0, calls cAI_purgeMissionRiders() only when NumberOfMissionRidersLoaded is
 * positive, then cAI_initComputerRiders(), which also sets IsAIReadyToRace.
 */
void cAI::initAIRiders()
{
    NumberOfActorsRequired = 0;
    if (NumberOfMissionRidersLoaded > 0)
    {
        purgeMissionRiders();
    }
    initComputerRiders();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initAIActors);
#ifdef SKIP_ASM
extern "C" void cAI_initComputerActors(cAI*);

/**
 * Sets how many AI actors are needed and creates them, unless the race is on game path 1 or 2.
 *
 * Fetches the BE interface (result unused). Only when the new race's cGamePath (newRace.cGamePath) is 0 does it store
 * @p n in NumberOfActorsRequired and call cAI_initComputerActors(); path 2 is online play.
 *
 * @param n  number of AI actors to create
 */
void cAI::initAIActors(int n)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == 0)
    {
        NumberOfActorsRequired = n;
        initComputerActors();
    }
}
#endif

extern "C" void* cAI_commonInit(cAI*, bool);

//100%
INCLUDE_ASM("ai/ai", cAI_resolveRace__FPv);
#ifdef SKIP_ASM
/**
 * Re-runs the AI's shared race initialisation when an event or the next heat restarts.
 *
 * Just cAI_commonInit(self, 0): the computer and mission riders are reset, the human riders and EventTimerTick are
 * kept. On Tour's resolveRace first waits for isAILoadedAndReady(); retail has no such wait.
 *
 * @return cAI_commonInit's value, which has no meaning (On Tour's resolveRace returns void; the callers ignore it)
 */
void* cAI::resolveRace()
{
    return this->commonInit(false);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initFreeride);
#ifdef SKIP_ASM
extern "C" void cAI_setRaceRankType(cAI* self, int mode);

/**
 * Prepares the AI for free ride: the shared init without the human riders, then no race ranking.
 *
 * Calls cAI_commonInit(self, 0) (resets the computer riders, keeps EventTimerTick) and cAI_setRaceRankType(self,
 * AI_RR_None).
 */
void cAI::initFreeride()
{
    commonInit(false);
    setRaceRankType(AI_RR_None);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_setRaceRankType);
#ifdef SKIP_ASM
/**
 * Sets the race rank type and seeds every rider's place to match it.
 *
 * Stores @p mode in RaceRankType. AI_RR_None sets each rider's place word (+0xEC, which the ranking pass writes) to 0;
 * any other type sets it to the rider's slot index.
 *
 * @param mode  the rank type (On Tour tRaceRankType type); AI_RR_None puts every rider at place 0
 */
void cAI::setRaceRankType(tRaceRankType mode)
{
    RaceRankType = mode;
    if (mode == AI_RR_None)
    {
        for (int i = 0; i < NumberOfRidersAllocated; i++)
        {
            Riders[i]->RaceRanking = 0;
        }
    }
    else
    {
        for (int i = 0; i < NumberOfRidersAllocated; i++)
        {
            Riders[i]->RaceRanking = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_reinitMissionRiders);
#ifdef SKIP_ASM
extern "C" void cAI_initMissionRiders(cAI*);

/**
 * Re-runs the mission rider setup followed by the shared AI initialisation.
 *
 * Calls cAI_initMissionRiders() and then cAI_commonInit(self, 0).
 */
void cAI::reinitMissionRiders()
{
    initMissionRiders();
    commonInit(false);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_update);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void cRider_updateSplitPaused(void* rider);
extern "C" void cRider_updateSplit1(void* rider);
extern "C" void cRider_updateSplit2(void* rider);
extern "C" void cRider_updateSplit3(void* rider);
extern "C" void cRider_updateSplit4(void* rider);
extern "C" void cRider_updateSplit6(void* rider);
extern "C" void cRider_updateSplit7(void* rider);
extern "C" void cRider_updateSplit8(void* rider);
extern "C" void cRider_updateSplit10(void* rider);
extern "C" void cRider_updateSplit11(void* rider);
extern "C" void cRider_updateSplit12(void* rider);
extern "C" void cRider_updateSplitMiscFX(void* rider);



/**
 * Runs one AI tick: the online check, the state machine, the group AI and every active rider's update passes.
 *
 * Calls cAI_onlineAICheck, cAI_AIStateUpdate() and cAI_UpdateGroupAI (group AI), then gathers the
 * riders: with a mission rider loaded, player 0 and, unless PlaybackMan's mode (+0x70) is 0, the mission
 * rider; otherwise the players, the computers (if ComputerRidersActive) and the actors (if
 * ComputerActorsActive). Each pass (cRider_updateSplit1..12, then the rider handler's FX parts) runs over all
 * of them before the next; while bit 0 of cPauseState_Flags (pause flags) is set only cRider_updateSplitPaused runs.
 * Ends with the FocusMan (cFocusMan_update) and DangerMan (cDangerMan_Update) updates and AITick++.
 */
// Updates every active rider: players, computers and others, in fixed passes.
void cAI::update()
{
    cRider* riders[8];
    cRiderHandler* handlers[8];
    int n = 0;
    int i;
    onlineAICheck();
    AIStateUpdate();
    UpdateGroupAI();
    if (NumberOfMissionRidersLoaded > 0 && NumberOfPlayersAllocated > 0) {
        cPlaybackMan* x = SSXApp->Game->PlaybackMan;
        if (((char*)x) != 0 && x->State == 0) {
            n = 1;
            riders[0] = Players[0];
            cRider* focus = MissionRiders[0];
            focus->updateFocus();
        } else {
            cRider** riderSlot = &riders[n];
            *riderSlot = Players[0];
            n = 2;
            riders[1] = MissionRiders[0];
            cRider* focus = Players[0];
            focus->updateFocus();
        }
    } else {
        for (int i = 0; i < NumberOfPlayersAllocated; i++) {
            n++;
            riders[n - 1] = Players[i];
        }
        if (ComputerRidersActive)
            for (int i = 0; i < NumberOfComputersAllocated; i++) {
                n++;
                riders[n - 1] = Computers[i];
            }
        if (ComputerActorsActive)
            for (int i = 0; i < NumberOfActorsAllocated; i++) {
                n++;
                riders[n - 1] = Actors[i];
            }
    }
    if (cPauseState_Flags & 1) {
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplitPaused(riders[i]); }
    } else {
        for (i = 0; i < n; i++) handlers[i] = riders[i]->mRiderHandler;
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit1(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit2(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit3(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit4(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); riders[i]->updateSplit5(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit6(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit7(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit8(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); riders[i]->updateSplit9(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit10(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit11(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplit12(riders[i]); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cBoardWakeFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cBoardSparkFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cBoardTrailFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cSpeedBoostFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cTrickBoostFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cAirStreamerFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cAngerFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cPlayerIndicatorFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cDynamicSprayFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cPunchFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); handlers[i]->cCheatFX::update(); }
        for (i = 0; i < n; i++) { PC_HOOK(ai_rider, riders[i]); cRider_updateSplitMiscFX(riders[i]); }
    }
    PC_HOOK(ai_rider, 0); // PC: the passes are over (the shared AIrand stream again; pc/net/race.cpp)
    cFocusMan_update((sFocusBoxes*)FocusMan);
    DangerMan->Update();
    AITick++;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_updateAnimation);
#ifdef SKIP_ASM
/**
 * Advances every rider's animation by one frame and rebuilds their skeletons.
 *
 * For each of the NumberOfRidersAllocated riders (Riders[]): cRider_updateAnimation(rider, 1.0f), cRider_updateSkeleton (On
 * Tour cRider::updateSkeleton) and cAnimModel_buildSkelMatrices on the rider's mAnimModel. Used when an event
 * start loses focus, so the riders are posed before the first rendered frame.
 */
void cAI::updateAnimation()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        Riders[i]->updateAnimation(1.0f);
        Riders[i]->updateSkeleton();
        Riders[i]->mAnimModel->buildSkelMatrices();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_render);
#ifdef SKIP_ASM
/**
 * Draws every active rider and its per-rider effects, pass by pass across all riders.
 *
 * First gives each allocated rider whose mRenderFlag is 0 and mSafeRenderTick is unset (-1) a safe render tick of
 * GrMan's slot 114 value + 4. Then gathers the riders as cAI_update does: with a mission rider loaded (and a
 * player), only player 0 when PlaybackMan exists with mode (+0x70) 0, else the mission rider; otherwise the
 * players, the computers (if ComputerRidersActive) and the actors (if ComputerActorsActive). Each pass runs over
 * all of them: cRider_renderClip (visibility), then lights, body and shadow for visible riders, the board trails
 * (renderBoardTrails on each handler's cBoardTrailFX, +0x520), the player indicator, cheat, board wake, air streamer,
 * speed boost and trick boost FX, then for visible riders board sparks, cAngerFX (cAngerFX_render), cDynamicSprayFX
 * (cDynamicSprayFX_render) and punch FX, and finally cRider_renderAttachedEmitterFX per rider.
 */
void cAI::render()
{
    cRider* riders[8];
    cRiderHandler* sub[8];
    int active[8];
    cBoardTrailFX* ptrs[16];
    int n;
    int i;

    for (n = 0; n < NumberOfRidersAllocated; n++) {
        cRider* curRider = Riders[n];
        if (curRider->mRenderFlag == 0 && curRider->mSafeRenderTick == cRider::kSafeRenderTickUnset) {
            cPS2GraphicsMan* ps2GraphicsMan = GrMan;
            int frameTick = ps2GraphicsMan->getCurrentFrameCount();
            Riders[n]->mSafeRenderTick = frameTick + 4;
        }
    }
    n = 0;
    if (NumberOfMissionRidersLoaded > 0 && NumberOfPlayersAllocated > 0) {
        cPlaybackMan* x = SSXApp->Game->PlaybackMan;
        if (((char*)x) != 0 && x->State == 0) {
            riders[n++] = Players[0];
        } else {
            riders[n++] = MissionRiders[0];
        }
    } else {
        for (i = 0; i < NumberOfPlayersAllocated; i++) {
            riders[n++] = Players[i];
        }
        if (ComputerRidersActive != 0) {
            for (i = 0; i < NumberOfComputersAllocated; i++) {
                riders[n++] = Computers[i];
            }
        }
        if (ComputerActorsActive != 0) {
            for (i = 0; i < NumberOfActorsAllocated; i++) {
                riders[n++] = Actors[i];
            }
        }
    }
    for (i = 0; i < n; i++) {
        active[i] = riders[i]->renderClip();
        sub[i] = riders[i]->mRiderHandler;
    }
    for (i = 0; i < n; i++) {
        if (active[i]) riders[i]->renderLights();
    }
    for (i = 0; i < n; i++) {
        if (active[i]) riders[i]->renderBody();
    }
    for (i = 0; i < n; i++) {
        if (active[i]) riders[i]->renderShadow();
    }
    for (i = 0; i < n; i++) {
        ptrs[i] = sub[i];
    }
    renderBoardTrails((char**)ptrs, n);
    for (i = 0; i < n; i++) sub[i]->cPlayerIndicatorFX::render();
    for (i = 0; i < n; i++) sub[i]->cCheatFX::render();
    for (i = 0; i < n; i++) sub[i]->cBoardWakeFX::render();
    for (i = 0; i < n; i++) sub[i]->cAirStreamerFX::render();
    for (i = 0; i < n; i++) sub[i]->cSpeedBoostFX::render();
    for (i = 0; i < n; i++) sub[i]->cTrickBoostFX::render();
    for (i = 0; i < n; i++) {
        if (active[i]) sub[i]->cBoardSparkFX::render();
    }
    for (i = 0; i < n; i++) {
        if (active[i]) sub[i]->cAngerFX::render();
    }
    for (i = 0; i < n; i++) {
        if (active[i]) sub[i]->cDynamicSprayFX::render();
    }
    for (i = 0; i < n; i++) {
        if (active[i]) sub[i]->cPunchFX::render();
    }
    for (i = 0; i < n; i++) riders[i]->renderAttachedEmitterFX();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_loadRiders);
#ifdef SKIP_ASM
/**
 * Loads the next rider that is not loaded yet; at most one rider per call.
 *
 * Walks Riders[0 .. NumberOfRidersAllocated) and calls cRider_loadRider() on the first one for which
 * cRider_isLoaded() is 0, then stops.
 */
void cAI::loadRiders()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        if (Riders[i]->isLoaded() == 0)
        {
            cRider_loadRider(Riders[i]);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_restart);
#ifdef SKIP_ASM
/**
 * Restarts the AI in a given state: resets the focus and danger managers, the AI state and the riders.
 *
 * Clears CurrentAIState and its handler first, so cAI_setAIState() installs @p state with no previous state;
 * then cAI_commonInit(self, 1) resets every rider, humans included, and the event timer.
 *
 * @param state  the AI state to start in (tAIState: 1 GameInit .. 5 Race, 6 EndRace, 7 Shutdown)
 */
void cAI::restart(tAIState state)
{
    FocusMan->reset();
    DangerMan->Reset();
    CurrentAIStateHandler = 0;
    CurrentAIState = 0;
    setAIState(state);
    commonInit(true);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_commonInit);
#ifdef SKIP_ASM


/**
 * Shared (re)initialisation for a new run: resets the group AI records, the tick and timers, and the riders.
 *
 * Calls cAI_InitGroupAI (cAI_RefreshGroupAI), zeroes AITick and CountdownTicksLeft, sets EndOfRaceTimer to -1
 * and zeroes EventTimerTick only when @p flag is set. Each computer rider (cRider vtable slot 9), or every
 * rider when @p flag is set, has its stats (metrix + 0xFC) recorded by cBEScoreInterface_processRiderStats and is reset
 * (cRider_initAlways); the mission riders are always reset.
 *
 * @param flag  On Tour's shouldInitHuman: also reset the human riders and the event timer
 * @return nothing meaningful: the body has no return statement (On Tour's commonInit returns void)
 */
void* cAI::commonInit(bool flag)
{
    InitGroupAI();
    AITick = 0;
    if (flag != 0)
    {
        EventTimerTick = 0;
    }
    EndOfRaceTimer = -1;
    CountdownTicksLeft = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        cBeing& being = *Riders[i];
        if (being.isComputer() || flag != 0)
        {
            cBEScoreInterface::processRiderStats(i, &Riders[i]->mMetrix->Totals);
            Riders[i]->initAlways();
        }
    }
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++)
    {
        MissionRiders[i]->initAlways();
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds the loop's last compare)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("ai/ai", AITick);
#ifdef SKIP_ASM
/**
 * Returns the AI's frame counter, the game-wide tick the riders time their events with.
 *
 * Reads SSXApp->Game->AI->AITick (cAI +0x08), which cAI_commonInit zeroes at the start of every run.
 *
 * @return the current AITick
 */
extern "C" int AITick()
{
    return SSXApp->Game->AI->AITick;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_InitPlayers);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern cPadCache* PadCache;
extern "C" void cAI_applyPlayerRulesCustom(cAI* self, cPlayer* obj, int i);
// PORT: EA's tagged operator new takes the memory type as an int ([O] On Tour: operator new(unsigned int size,
// const char* name, int type, int headersize)); retail passes the player's as an int, the other riders' unsigned.
void* operator new(unsigned int size, const char* name, int type, int headersize) __asm__("cMemMan_alloc");
void cBENewRaceInterface_assignPlayer(void*, int, int) __asm__("cBENewRaceInterface_assignPlayer__FPvii");

static inline void SetHud_IP(cPlayer* obj, cInput* input, cPadDevice* pad)
{
    obj->Input = input;
    obj->Pad = pad;
}

static inline cPadDevice* HudTab_IP(int ch)
{
    return PadCache->PadDevices[ch];
}


/**
 * Creates the human players' riders from slot 0 and connects their input, pad, focus box and rules.
 *
 * Per human (newRace.iNumberHumans) allocates a "Player" (0x1950): Players[i] = it, Riders[i] = its cRider with
 * mAIIndex = mViewIndex = i. Its Input is SSXApp->Inputs[c] (c = the player's controller ID), bound to the input map
 * that cBENewPlayerInterface_getControllerMapping names, and its Pad the PadCache pad c. Online the remote player (on
 * the host kGuestPlayer, on the guest kHostPlayer) gets a remote InputSync input (cInputSync_createremoteinput), no
 * pad, mIsLocal = 0 and finally mViewIndex -2; the local one a synced input. Also applies the custom rules,
 * cRider_initOnce() and assignPlayer(i, i); both counts become the player count.
 *
 */
// Creates the human players' riders and hooks them up to their input and HUD slots.
void cAI::InitPlayers()
{
    for (int k = kMaxPlayers - 1; k >= 0; k--)
        Players[k] = 0;
    int idx = 0;
    cBENewRaceInterface* rm = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    int i = 0;
    int nPlayers = 0;
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    SSXApp->BE->getInterface(7);
    int n = cBENewRaceInterface_newRace.iNumberHumans;
    for (; i < n; i++) {
        int ch = iface->getRiderCtrlID(i);
        cPlayer* obj = new ("Player", (int)0x80000000, 0) cPlayer;
        Riders[i] = obj;
        Riders[i]->mAIIndex = idx;
        Riders[i]->mViewIndex = idx;
        int ctrl = iface->getControllerMapping(idx);
        if (PC_HOOK_HANDLED(race_player_input, obj, i, ctrl)) {
            // PC: a descriptor race's human past the app's two inputs has its own (pc/net/race.cpp)
        } else if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
            if ((cBENetworkInterface_networkOpt.bIsHost != 0 && i != kGuestPlayer)
                || (cBENetworkInterface_networkOpt.bIsHost == 0 && i != kHostPlayer)) {
                cSSXApp* app = SSXApp;
                cInput** box = &app->Inputs[0];
                box += ch;
                (*box)->Map = app->InputMaps[ctrl];
                SetHud_IP(obj, app->Game->InputSync->createlocalinput(*box), HudTab_IP(ch));
            } else {
                cSSXApp* app = SSXApp;
                obj->mIsLocal = 0;
                SetHud_IP(obj, app->Game->InputSync->createremoteinput(app->InputMaps[ctrl]), 0);
            }
        } else {
            cSSXApp* app = SSXApp;
            cInput** box = &app->Inputs[0];
            cPadCache* cache = PadCache;
            box += ch;
            (*box)->Map = app->InputMaps[ctrl];
            SetHud_IP(obj, *box, cache->PadDevices[ch]);
            Riders[i]->mViewIndex = idx;
        }
        obj->addFocusBox();
        nPlayers++;
        obj->addRiderMetrix();
        applyPlayerRulesCustom(obj, i);
        obj->BoostPowerBar = 0.0f;
        Riders[i]->initOnce(false);
        rm->assignPlayer(idx, idx);
        idx++;
        Players[i] = obj;
    }
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        if (cBENetworkInterface_networkOpt.bIsHost != 0) {
            Players[0]->mViewIndex = 0;
            Players[1]->mViewIndex = -2;
        } else {
            Players[0]->mViewIndex = -2;
            Players[1]->mViewIndex = 0;
        }
    }
    PC_HOOK(race_players, this); // PC: other machines' humans are remote (pc/net/race.cpp)
    rm->submit();
    NumberOfRidersAllocated = idx;
    NumberOfPlayersAllocated = nPlayers;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initMissionRiders);
#ifdef SKIP_ASM
/**
 * Creates the mission rider (at most one) after the riders already allocated, driven by the playback input.
 *
 * Does nothing when a mission rider is loaded. Builds a cMissionRider ("MissionRider", 0x1950, constructor
 * inlined) with Input = PlaybackMan +0x6C and no pad, scales its anim model by 0.5, sets its seven stats to
 * 25 (cBEStatInterface_setStatLevel(.., 5)), gives it the next slot (mAIIndex; mViewIndex 0), a focus box and metrics, and
 * adds one to NumberOfRidersAllocated and NumberOfMissionRidersLoaded.
 *
 */
void cAI::initMissionRiders()
{
    if (NumberOfMissionRidersLoaded > 0)
        return;
    cBENewRaceInterface* rm = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cPlaybackMan* playbackMan = SSXApp->Game->PlaybackMan;
    int idx = NumberOfRidersAllocated;
    cMissionRider* obj = new ("MissionRider", 0x80000000, 0) cMissionRider;
    obj->Input = playbackMan->Input;
    obj->Pad = 0;
    obj->mAnimModel->setScale(0.5f, 0.5f);
    ((cBEStatInterface*)cBE::getBE()->getInterface(3))->setStatLevel(idx, 5);
    Riders[idx] = obj;
    Riders[idx]->mAIIndex = idx;
    Riders[idx]->mViewIndex = 0;
    obj->addFocusBox();
    obj->addRiderMetrix();
    Riders[idx]->initOnce(false);
    rm->assignPlayer(idx, idx);
    idx++;
    MissionRiders[NumberOfMissionRidersLoaded] = obj;
    NumberOfRidersAllocated = idx;
    NumberOfMissionRidersLoaded++;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initComputerRiders);
#ifdef SKIP_ASM
struct cRider;
extern "C" void cAI_applyComputerRulesCustom(cAI* self, cComputer* rider);

/**
 * Creates the computer riders still missing up to newRace.iNumberAI and marks the AI ready to race.
 *
 * Each takes the next rider slot: a "ComputerRider" cComputer (0x1A90, not an actor) whose cRider gets
 * mAIIndex = slot and mViewIndex -1; the slot keeps its character with controller -1. Then metrics, a stat
 * level (cComputer_setAttributeLevels), its difficulty, the custom computer rules and assignPlayer(slot, slot). Finally
 * updates NumberOfRidersAllocated and sets IsAIReadyToRace to 1.
 *
 */
void cAI::initComputerRiders()
{
    cBEInterface* rm = cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int n = cBENewRaceInterface_newRace.iNumberAI - NumberOfComputersAllocated;
    int idx = NumberOfRidersAllocated;
    for (int i = 0; i < n; i++)
    {
        int ch = iface->getRiderCharID(idx);
        cComputer* obj = new ("ComputerRider", 0x80000000, 0) cComputer(0);
        cRider** slot = &Riders[idx];
        cRider* rider = obj;
        *slot = rider;
        rider->mAIIndex = idx;
        iface->setRiderCtrlID(idx, -1);
        iface->setRiderCharID(idx, ch);
        iface->submit();
        cRider* slotRider = *slot;
        int noController = -1;
        slotRider->mViewIndex = noController;
        obj->addRiderMetrix();
        obj->setAttributeLevels();
        obj->updateRiderDifficulty();
        applyComputerRulesCustom(obj);
        cBENewRaceInterface_assignPlayer(rm, idx, idx);
        Computers[NumberOfComputersAllocated] = obj;
        NumberOfComputersAllocated++;
        idx++;
    }
    rm->submit();
    iface->submit();
    NumberOfRidersAllocated = idx;
    IsAIReadyToRace = 1;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initComputerActors);
#ifdef SKIP_ASM
struct cRider;

/**
 * Creates the computer actors (podium riders) still missing up to NumberOfActorsRequired.
 *
 * Actor k uses the character PodiumActorList[k] and the next rider slot: a "ComputerActorRider" cComputer
 * (0x1A90, actor) with mAIIndex = slot, mViewIndex -1, controller -1, player-record byte 0x12 = 0
 * (cBENewPlayerInterface_setRiderCheatCharID) and metrics. PodiumActorList has 2 entries, so a third actor would read Riders[0]. Updates
 * NumberOfRidersAllocated.
 */
void cAI::initComputerActors()
{
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int n = NumberOfActorsRequired - NumberOfActorsAllocated;
    int idx = NumberOfRidersAllocated;
    for (int i = 0; i < n; i++)
    {
        int ch = PodiumActorList[NumberOfActorsAllocated];
        cComputer* obj = new ("ComputerActorRider", 0x80000000, 0) cComputer(1);
        cRider* rider = obj;
        Riders[idx] = rider;
        rider->mAIIndex = idx;
        iface->setRiderCtrlID(idx, -1);
        iface->setRiderCharID(idx, ch);
        iface->setRiderCheatCharID(idx, 0);
        iface->submit();
        cRider* slotRider = Riders[idx];
        int noController = -1;
        slotRider->mViewIndex = noController;
        obj->addRiderMetrix();
        Actors[NumberOfActorsAllocated] = obj;
        NumberOfActorsAllocated++;
        idx++;
    }
    iface->submit();
    NumberOfRidersAllocated = idx;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isAILoadedAndReady);
#ifdef SKIP_ASM
/**
 * Tells whether every allocated rider has finished loading.
 *
 * Checks cRider_isLoaded() on all of Riders[0 .. NumberOfRidersAllocated) without stopping early.
 *
 * @return 1 when all riders are loaded (or there are none), otherwise 0
 */
int cAI::isAILoadedAndReady()
{
    int result = 1;
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        if (Riders[i]->isLoaded() == 0)
        {
            result = 0;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isRiderCharacterRanked);
#ifdef SKIP_ASM
/**
 * Returns whether rider @p idx's character is one of the first six entries of cGameModeMan::iCharRank.
 *
 * Reads SSXApp->GameModeMan->iCharacters[idx] and compares it with cGameModeMan::iCharRank[0..5] (one of
 * cGameModeMan's sorted score
 * / rank tables, fe/ovstatepause uses it as a list of rider indices). Used by cAI_prepareToPurgeExpiredRiders and cAI_isReadyToPurgeExpiredRiders with each
 * computer rider's getAIIndex.
 *
 * @param idx  the rider's AI index
 * @return 1 when found, else 0
 */
int cAI::isRiderCharacterRanked(int idx)
{
    cGameModeMan* tbl = SSXApp->GameModeMan;
    int characterId = tbl->iCharacters[idx];
    int found = 0;
    for (int i = 0; i < 6; i++) {
        if (characterId == cGameModeMan::iCharRank[i]) found = 1;
    }
    return found;
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_hasRaceStarted);
#ifdef SKIP_ASM
/**
 * Returns whether the AI's CurrentAIState is AIS_Race.
 *
 * Nothing in the source calls it.
 *
 * @return true while racing, else false
 */
bool cAI::hasRaceStarted()
{
    return CurrentAIState == AIS_Race;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isRaceFinished);
#ifdef SKIP_ASM
static inline bool aiRiderOk12A250(char* vrider)
{
    cPlayer* rider = (cPlayer*)vrider;
    return rider->mFinishTime >= 0.0f;
}

/**
 * Tells whether every human player has crossed the finish line.
 *
 * A player counts as finished once its rider's mFinishTime is >= 0; computer riders are not checked.
 *
 * @return true when all players have finished (or there are none), otherwise false
 */
bool cAI::isRaceFinished()
{
    for (int i = 0; i < NumberOfPlayersAllocated; i++)
    {
        bool ok = aiRiderOk12A250(((char*)Players[i]));
        if (!ok && !PC_HOOK_HANDLED(net_leaver_out, i)) // PC: online, a rider whose player is gone (pc/net/leaver.cpp)
        {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_swaploadPathFile);
#ifdef SKIP_ASM
extern "C" void cPathSys_loadPaths(void*, int);
/**
 * Swaps in a different AI path file: purges the loaded paths, loads the new file and re-initialises every rider's
 * path.
 *
 * Calls cPathSys_purgePaths (On Tour cPathSys::purgePaths) and cPathSys_loadPaths on PathSys (gPaths) with the file, then
 * cRider_initPath (cRider::initPath(false)) on each of the NumberOfRidersAllocated Riders.
 *
 * @param filename  the path file name, passed as an int (On Tour const char* filename)
 */
void cAI::swaploadPathFile(int filename)
{
    int i;
    ((cPathSys*)gPaths)->purgePaths();
    cPathSys_loadPaths(gPaths, filename);
    for (i = 0; i < NumberOfRidersAllocated; i++) {
        Riders[i]->initPath(false);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_swaploadInjectedPathFile);
#ifdef SKIP_ASM
extern "C" int cPathSys_loadInjectedPaths(void* self, int v);

/**
 * Accepts or refuses an injected AI path file and, when accepted, swaps it in as the course path data.
 *
 * In BE sections 0x11-0x15, game mode kGAMEMODE_TIMECHALLENGE or game event kGAMEEVENT_POINTS_PEAK3 takes only UID
 * 1 and game mode kGAMEMODE_PNTSCHALLENGE only UID 2; every
 * other case refuses UIDs 1 and 2, and sections 0x16 and up refuse all files. On acceptance frees the old
 * data of the path object gPaths, loads the file into it and re-attaches each rider's path state
 * (cRider_initPath) if there is an AI.
 *
 * @param uiSectionID  the world section the file came with (On Tour uiSectionID); its back-end section decides
 * @param mode  the file's UID (On Tour uiUID); 1 and 2 are the game-mode-specific variants
 * @param data  the path file data (On Tour data)
 * @return true when the file was loaded, false when it was refused
 */
bool cAI::swaploadInjectedPathFile(unsigned int uiSectionID, unsigned int mode, int data)
{
    int lvl = SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(uiSectionID);
    if (PC_HOOK_HANDLED(freeroam_paths, lvl)) // PC: a multi-rider free ride keeps its start's paths (pc/net)
        return false;
    cBE::getBE()->getInterface(0);
    if ((unsigned)(lvl - 17) < 5)
    {
        signed char* newRace = (signed char*)((char*)&cBENewRaceInterface_newRace);
        if (newRace[72] == kGAMEMODE_TIMECHALLENGE || newRace[74] == kGAMEEVENT_POINTS_PEAK3)
        {
            if (mode != 1)
                return false;
            goto ok;
        }
        if (newRace[72] == kGAMEMODE_PNTSCHALLENGE)
        {
            if (mode != 2)
                return false;
            goto ok;
        }
    }
    if (mode == 1 || mode == 2)
        return false;
ok:
    if (lvl < 22)
    {
        if (PC_HOOK_HANDLED(marathon_paths, lvl, (char*)data)) // PC: a Marathon run keeps each location's (pc/net)
            return true;
        ((cPathSys*)gPaths)->purgePaths();
        cPathSys_loadInjectedPaths(gPaths, data);
        if ((void*)SSXApp->Game->AI == 0)
            return true;
        for (int i = 0; i < NumberOfRidersAllocated; i++)
        {
            Riders[i]->initPath(false);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_removeInjectedFile);
#ifdef SKIP_ASM
/**
 * Drops the AI path data injected with a world chunk when that chunk is unloaded.
 *
 * When the world section's back-end section (cSectionMan_getBESectionIDFromWorldSectionID) is below 22 it calls
 * cPathSys_removeInjectedPathFile on gPaths, which has an empty body in retail, so the call does nothing. Called by
 * cPS2ChunkResolve_unresolve for resource type 14; the load side is cAI_swaploadInjectedPathFile.
 *
 * @param worldSectionID  the unloaded chunk's world section (its resource id)
 */
void cAI::removeInjectedFile(unsigned int worldSectionID)
{
    if (SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(worldSectionID) < 22)
    {
        ((cPathSys*)gPaths)->removeInjectedPathFile();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isPathFileLoaded);
#ifdef SKIP_ASM
extern "C" void cPathSys_isPathfileLoaded(int *);

/**
 * Returns whether the AI path file is loaded: gPaths' loaded flag (+0x4C, via cPathSys_isPathfileLoaded).
 *
 * The C body discards the value, but cPathSys_isPathfileLoaded's result is left in v0, so callers get the flag. The flag is set to
 * 1 by cPathSys_loadPaths when the path pack loads. Nothing in the source calls it.
 */
void cAI::isPathFileLoaded() {
    cPathSys_isPathfileLoaded((int*)&gPaths);
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_reinitRiderPaths);
#ifdef SKIP_ASM
/**
 * Re-initialises every allocated rider's path: cRider_initPath(Riders[i], 0) for i below NumberOfRidersAllocated.
 *
 * Nothing in the source calls it.
 */
void cAI::reinitRiderPaths()
{
    int i;
    for (i = 0; i < NumberOfRidersAllocated; i++) {
        Riders[i]->initPath(false);
    }
}
#endif
//100%
INCLUDE_ASM("ai/ai", func_0012A558);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty body). Nothing in the source calls it.
 */
extern "C" void func_0012A558(void) {

}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_teleportRiderToEnd);
#ifdef SKIP_ASM
// PORT: prototype mismatch. cRider_setControlState/cRider_setMotionState are defined with one param, but callers pass a
// mode in $a1.

static inline int NodeCount_A560(char* vtree)
{
    cPathSys* tree = (cPathSys*)vtree;
    return tree->NumTrackPaths;
}

static inline t4Vector Front_A560(cRider* rider)
{
    return rider->mMatrix.row[1];
}

/**
 * Puts all riders, or one, back at the start of the first AI path that has a marker distance, facing along the path.
 *
 * Walks gPaths' nodes (count at gPaths + 0x10, cPathSys_getTrackPath) to the first whose cTrackPath_getFinishLineParam
 * distance is not -1. The position is the path point 1000 units before that distance (at least 0), the facing is the
 * normalised vector from there to the point at the distance (the rider's current front row when that is shorter than
 * 1). Each chosen rider (all when @p which is kAllRiders) gets cRider_setControlState and cRider_setMotionState with 0
 * and is placed with cRider_putAt (mode 5). Only the first such node is used. Nothing in the source calls it.
 *
 * @param which  the rider index to move, or -1 (kAllRiders) for all riders
 */
// Puts the riders (all, or only rider `which`) back on the first path node that has a distance, facing along the path.
void cAI::teleportRiderToEnd(int which)
{
    const int kAllRiders = -1; // @p which: move every rider
    int n = NodeCount_A560(gPaths);
    for (int i = 0; i < n; i++) {
        void* node = ((cPathSys*)gPaths)->getTrackPath(i);
        float markerDist = cTrackPath::getFinishLineParam((cPath*)node);
        if (markerDist != -1.0f) {
            float back = markerDist - 1000.0f;
            if (back < 0.0f)
                back = 0.0f;
            t4Vector ahead = ((cPath*)node)->getPathPos(0, markerDist);
            t4Vector pos = ((cPath*)node)->getPathPos(0, back);
            for (int j = 0; j < NumberOfRidersAllocated; j++) {
                if (which == kAllRiders || which == j) {
                    Riders[j]->setControlState(0);
                    Riders[j]->setMotionState(0);
                    t4Vector dir = Vec4SubNoClobber(ahead, pos);
                    float len = Vec4Length(dir);
                    if (len > 1.0f)
                        Vec4DivInPlaceNoClobber(dir, len);
                    else
                        dir = Front_A560(Riders[j]);
                    Riders[j]->putAt(pos, (const float*)&dir, 0.0f, 5);
                }
            }
            return;
        }
    }
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_teleportRiderToEndInPosition);
#ifdef SKIP_ASM
// NOTE: float before the flags pointer. EABI numbers int and float args separately, so this is the same ABI as
// the (self, int*, float) definition; this caller's arg-load order needs it (every other landed user is order-neutral).
// cPath::getPathPos takes (inRange, pathParam); the retail code here sets the float up first, which this order
// reproduces (on the PS2 it travels in $f12 either way). The host passes the definition's order.
#ifdef HOST
static inline t4Vector cPath_getPathPos_A768(void* path, float t, int* inRange)
{
    return ((cPath*)path)->getPathPos(inRange, t);
}
#else
t4Vector cPath_getPathPos_A768(void* path, float t, int* inRange) __asm__("cPath_getPathPos");
#endif /* HOST */
// PORT: prototype mismatch. cRider_setControlState/cRider_setMotionState are defined with one param, but callers pass a
// mode in $a1.

static inline int NodeCount_A768(char* vtree)
{
    cPathSys* tree = (cPathSys*)vtree;
    return tree->NumTrackPaths;
}

static inline t4Vector Front_A768(cRider* rider)
{
    return rider->mMatrix.row[1];
}

/**
 * Lines the first @p n riders up behind the first AI path node that has a marker distance, 1000 units apart, with
 * staggered time penalties.
 *
 * Finds the node like cAI_teleportRiderToEnd. Rider j (while riders remain) is placed with mode 5, after cRider_setControlState
 * / cRider_setMotionState with 0, at markerDist - k * 1000 (at least 0) facing along the path, with mPenaltyTicks = k *
 * 3600 (one minute per place at 60 ticks/s), where k counts down from @p n. Rider 0 is placed furthest back and gets
 * the largest penalty. Nothing in the source calls it.
 *
 * @param n  how many riders to place
 */
// Puts the first `n` riders back on the first path node that has a distance, staggered 1000 units apart,
// each with a penalty of 3600 ticks per place.
void cAI::teleportRiderToEndInPosition(int n)
{
    int count = NodeCount_A768(gPaths);
    for (int i = 0; i < count; i++) {
        void* node = ((cPathSys*)gPaths)->getTrackPath(i);
        float markerDist = cTrackPath::getFinishLineParam((cPath*)node);
        if (markerDist != -1.0f) {
            for (int j = 0; j < NumberOfRidersAllocated; j++) {
                if (n == 0)
                    return;
                float back = markerDist - (float)n-- * 1000.0f;
                if (back < 0.0f)
                    back = 0.0f;
                t4Vector ahead = cPath_getPathPos_A768(node, markerDist, 0);
                t4Vector pos = cPath_getPathPos_A768(node, back, 0);
                Riders[j]->setControlState(0);
                Riders[j]->setMotionState(0);
                (Riders[j])->mPenaltyTicks = n * 3600 + 3600;
                t4Vector dir = Vec4SubNoClobber(ahead, pos);
                float len = Vec4Length(dir);
                if (len > 1.0f)
                    Vec4DivInPlaceNoClobber(dir, len);
                else
                    dir = Front_A768(Riders[j]);
                Riders[j]->putAt(pos, (const float*)&dir, 0.0f, 5);
            }
            return;
        }
    }
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeExpiredRiders);
#ifdef SKIP_ASM
// self is a cAI (no header yet): +0x48 is a list of rider objects (count at +0x80), each holding
// its cRider virtual-base pointer at +0x18.

/**
 * Hides the computer riders that cAI_isRiderCharacterRanked picks so they can be deleted safely later.
 *
 * For each allocated computer (Computers[i], its cRider at +0x18) whose mRenderFlag is set and whose getAIIndex passes
 * cAI_isRiderCharacterRanked: clears mRenderFlag and sets mSafeRenderTick to GrMan's virtual slot 114 result + 4 (a frame count a
 * few frames ahead). Nothing in the source calls it; it mirrors cAI_prepareToPurgeComputerRiders.
 */
void cAI::prepareToPurgeExpiredRiders()
{
    for (int i = 0; i < NumberOfComputersAllocated; i++)
    {
        char** list = (char**)((char*)&Computers);
        cRider* rider = *(cRider**)(list[i] + 0x18);
        if (rider->mRenderFlag != 0)
        {
            if (isRiderCharacterRanked(rider->getAIIndex()) != 0)
            {
                cRider* hiddenRider = *(cRider**)(list[i] + 0x18);
                hiddenRider->mRenderFlag = 0;
                hiddenRider->mSafeRenderTick = -1;
                cPS2GraphicsMan* ps2GraphicsMan = GrMan;
                cComputer* obj = (cComputer*)list[i];
                obj->mSafeRenderTick = ps2GraphicsMan->getCurrentFrameCount() + 4;
            }
        }
    }
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeExpiredRiders);
#ifdef SKIP_ASM
/**
 * Returns whether the computer riders that cAI_isRiderCharacterRanked picks can all be deleted now.
 *
 * Returns 0 when any allocated computer that is not yet safe to delete (cRider_isSafeToDelete) passes cAI_isRiderCharacterRanked,
 * else 1. Nothing in the source calls it; it mirrors cAI_isReadyToPurgeComputerRiders.
 *
 * @return 1 when every selected rider is safe to delete, else 0
 */
int cAI::isReadyToPurgeExpiredRiders()
{
    int i;
    int ok = 1;
    for (i = 0; i < NumberOfComputersAllocated; i++) {
        if (Computers[i]->isSafeToDelete() == 0) {
            if (isRiderCharacterRanked(Computers[i]->getAIIndex()) != 0)
                ok = 0;
        }
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeComputerRiders);
#ifdef SKIP_ASM
/**
 * Stops drawing the computer riders so they can be purged once the renderer no longer uses them.
 *
 * Clears ComputerRidersActive. For each of the NumberOfComputersAllocated Computers whose cRider still has its
 * mRenderFlag set, it clears the flag and stores in mSafeRenderTick the graphics manager's current frame count (GrMan
 * vtable slot 114) + 4; cAI_isReadyToPurgeComputerRiders then waits for that frame.
 */
void cAI::prepareToPurgeComputerRiders()
{
    ComputerRidersActive = 0;
    for (int i = 0; i < NumberOfComputersAllocated; i++)
    {
        cRider& computerRider = *Computers[i];
        if (computerRider.mRenderFlag != 0)
        {
            computerRider.mRenderFlag = 0;
            computerRider.mSafeRenderTick = -1;
            cPS2GraphicsMan* ps2GraphicsMan = GrMan;
            cComputer* rider = Computers[i];
            rider->mSafeRenderTick = ps2GraphicsMan->getCurrentFrameCount() + 4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeComputerRiders);
#ifdef SKIP_ASM
/**
 * Tells whether every computer rider can be deleted safely.
 *
 * Checks cRider_isSafeToDelete() on the cRider of each of Computers[0 .. NumberOfComputersAllocated), without
 * stopping early.
 *
 * @return 1 when all computer riders are safe to delete (or there are none), otherwise 0
 */
int cAI::isReadyToPurgeComputerRiders()
{
    int result = 1;
    for (int i = 0; i < NumberOfComputersAllocated; i++)
    {
        if (Computers[i]->isSafeToDelete() == 0)
        {
            result = 0;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeComputerActors);
#ifdef SKIP_ASM
/**
 * Stops drawing the computer actors so they can be purged once the renderer no longer uses them.
 *
 * Clears ComputerActorsActive. For each of the NumberOfActorsAllocated Actors whose cRider still has its mRenderFlag
 * set, it clears the flag and stores in mSafeRenderTick the graphics manager's current frame count (GrMan vtable slot
 * 114) + 4, which cAI_isReadyToPurgeComputerActors waits for.
 */
void cAI::prepareToPurgeComputerActors()
{
    ComputerActorsActive = 0;
    for (int i = 0; i < NumberOfActorsAllocated; i++)
    {
        cRider& actorRider = *Actors[i];
        if (actorRider.mRenderFlag != 0)
        {
            actorRider.mRenderFlag = 0;
            actorRider.mSafeRenderTick = -1;
            cPS2GraphicsMan* ps2GraphicsMan = GrMan;
            cComputer* rider = Actors[i];
            rider->mSafeRenderTick = ps2GraphicsMan->getCurrentFrameCount() + 4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeComputerActors);
#ifdef SKIP_ASM
/**
 * Tells whether every computer actor can be deleted safely.
 *
 * Checks cRider_isSafeToDelete() on the cRider of each of Actors[0 .. NumberOfActorsAllocated), without
 * stopping early.
 *
 * @return 1 when all actors are safe to delete (or there are none), otherwise 0
 */
int cAI::isReadyToPurgeComputerActors()
{
    int result = 1;
    for (int i = 0; i < NumberOfActorsAllocated; i++)
    {
        if (Actors[i]->isSafeToDelete() == 0)
        {
            result = 0;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeMissionRiders);
#ifdef SKIP_ASM
/**
 * Stops drawing the loaded mission riders so they can be deleted safely.
 *
 * For each of the NumberOfMissionRidersLoaded MissionRiders, takes its cRider (the virtual base) and, when
 * its mRenderFlag is set, clears it and resets mSafeRenderTick to -1.
 */
void cAI::prepareToPurgeMissionRiders()
{
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++)
    {
        cMissionRider* obj = MissionRiders[i];
        cRider& rider = *obj;
        if (rider.mRenderFlag != 0)
        {
            rider.mRenderFlag = 0;
            rider.mSafeRenderTick = -1;
        }
    }
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeMissionRiders);
#ifdef SKIP_ASM
/**
 * Tells whether every loaded mission rider may now be deleted.
 *
 * Asks cRider_isSafeToDelete for the rider of each of the NumberOfMissionRidersLoaded MissionRiders and does not
 * stop early at the first refusal.
 *
 * @return 1 when all mission riders are safe to delete, else 0
 */
int cAI::isReadyToPurgeMissionRiders()
{
    int i;
    int ok = 1;
    for (i = 0; i < NumberOfMissionRidersLoaded; i++) {
        cMissionRider* missionRider = MissionRiders[i];
        if (missionRider->isSafeToDelete() == 0)
            ok = 0;
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_purgeComputerRiders);
#ifdef SKIP_ASM
/**
 * Deletes the computer riders and drops them from the rider counts.
 *
 * Runs each non-null computer's virtual deleting destructor (cRider vtable slot 1, flags 3) and clears its
 * slot, subtracts NumberOfComputersAllocated from NumberOfRidersAllocated, then zeroes it and
 * ComputerRidersActive. Riders[] is not compacted: it keeps the stale pointers and only its count shrinks.
 *
 */
void cAI::purgeComputerRiders()
{
    for (int i = 0; i < NumberOfComputersAllocated; i++)
    {
        cComputer* computer = Computers[i];
        delete computer;
        Computers[i] = 0;
    }
    NumberOfRidersAllocated -= NumberOfComputersAllocated;
    NumberOfComputersAllocated = 0;
    ComputerRidersActive = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_purgeComputerActors);
#ifdef SKIP_ASM
/**
 * Deletes the computer actors and drops them from the rider counts.
 *
 * Runs each non-null actor's virtual deleting destructor (cRider vtable slot 1, flags 3) and clears its slot,
 * subtracts NumberOfActorsAllocated from NumberOfRidersAllocated, then zeroes it and ComputerActorsActive.
 * Riders[] is not compacted: it keeps the stale pointers and only its count shrinks.
 *
 */
void cAI::purgeComputerActors()
{
    for (int i = 0; i < NumberOfActorsAllocated; i++)
    {
        cComputer* actor = Actors[i];
        delete actor;
        Actors[i] = 0;
    }
    NumberOfRidersAllocated -= NumberOfActorsAllocated;
    NumberOfActorsAllocated = 0;
    ComputerActorsActive = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_purgeMissionRiders);
#ifdef SKIP_ASM
/**
 * Deletes the mission riders and drops them from the rider counts.
 *
 * Runs each non-null mission rider's virtual deleting destructor (cRider vtable slot 1, flags 3) and clears
 * its slot, subtracts NumberOfMissionRidersLoaded from NumberOfRidersAllocated, then zeroes it and
 * MissionRidersActive. Riders[] is not compacted: it keeps the stale pointers and only its count shrinks.
 *
 */
void cAI::purgeMissionRiders()
{
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++)
    {
        cMissionRider* missionRider = MissionRiders[i];
        delete missionRider;
        MissionRiders[i] = 0;
    }
    NumberOfRidersAllocated -= NumberOfMissionRidersLoaded;
    NumberOfMissionRidersLoaded = 0;
    MissionRidersActive = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_cleanupActors);
#ifdef SKIP_ASM
/**
 * Removes the computer-controlled actors and refreshes the group AI.
 *
 * Calls cAI_purgeComputerActors() and then cAI_RefreshGroupAI().
 */
void cAI::cleanupActors()
{
    purgeComputerActors();
    RefreshGroupAI();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_cleanupAfterRace);
#ifdef SKIP_ASM
/**
 * Removes the computer riders after a race and marks the AI as not ready to race.
 *
 * Calls cAI_purgeComputerRiders() and cAI_RefreshGroupAI(), then clears IsAIReadyToRace.
 */
void cAI::cleanupAfterRace()
{
    purgeComputerRiders();
    RefreshGroupAI();
    IsAIReadyToRace = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_cleanupAfterFreeride);
#ifdef SKIP_ASM
/**
 * Cleans up the AI manager after free ride: purges the mission riders, refreshes the group AI and clears
 * IsAIReadyToRace.
 */
void cAI::cleanupAfterFreeride()
{
    purgeMissionRiders();
    RefreshGroupAI();
    IsAIReadyToRace = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_shutdown);
#ifdef SKIP_ASM
extern "C" void cAI_purgeAnims(cAI*);

/**
 * Shuts the AI down: records every rider's stats, deletes all riders and frees the character animations.
 *
 * Passes each rider's stats (mMetrix->Totals) to cBEScoreInterface_processRiderStats, deletes the players (virtual
 * destructor, flags 3), purges the mission riders, computers and actors, zeroes NumberOfPlayersAllocated and
 * NumberOfRidersAllocated, calls cAI_purgeAnims() and sets RaceRankType to 0.
 */
void cAI::shutdown()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        cBEScoreInterface::processRiderStats(i, &Riders[i]->mMetrix->Totals);
    }
    for (int i = 0; i < NumberOfPlayersAllocated; i++)
    {
        cPlayer* player = Players[i];
        delete player;
        Players[i] = 0;
    }
    purgeMissionRiders();
    purgeComputerRiders();
    purgeComputerActors();
    NumberOfPlayersAllocated = 0;
    NumberOfRidersAllocated = 0;
    purgeAnims();
    RaceRankType = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_resetRidersStatTotals);
#ifdef SKIP_ASM
/**
 * Records each rider's race stats with the BE score code, then clears the rider's metrix totals.
 *
 * For every allocated rider, passes its mMetrix->Totals to cBEScoreInterface_processRiderStats() (which hands them to
 * cBEScoreInterface_processRiderBest() for profile indexes 0 and 1 only), then calls cRiderMetrix_resetTotals() on the
 * metrix.
 */
void cAI::resetRidersStatTotals()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        cBEScoreInterface::processRiderStats(i, &Riders[i]->mMetrix->Totals);
        Riders[i]->mMetrix->resetTotals();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_purgeAnims);
#ifdef SKIP_ASM
extern "C" void _$_14cAdfDataSource(void*, int);

/**
 * Unloads the character animation file that cAI_loadAnims() loaded.
 *
 * For the one entry of cAnimDataBase_TheAnimDataBase->DataSources: removes its animations from the game anim map
 * cGameAnimMap::TheGameAnimMap, clears the entry, frees the animation banks (cAnimDataBase_purgeChanCache) and deletes
 * the data source (cAdfDataSource::~cAdfDataSource, flags 3).
 */
void cAI::purgeAnims()
{
    int i;
    for (i = 0; i < 1; i++)
    {
        cAdfDataSource* bank = cAnimDataBase_TheAnimDataBase->DataSources[(unsigned char)i];
        if (bank != 0)
        {
            cGameAnimMap::TheGameAnimMap->remSource(bank);
            cAnimDataBase* animTable = cAnimDataBase_TheAnimDataBase;
            animTable->DataSources[(unsigned char)i] = 0;
            animTable->purgeChanCache();
            _$_14cAdfDataSource(bank, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_loadAnims);
#ifdef SKIP_ASM
extern "C" void FILESYS_addbigsync(char* name, int a1, int a2, void* out);
extern "C" void FILESYS_delbigsync(void* handle, int arg);
// PORT: the original passes the map to cGameAnimMap_testResolve(), whose symbol is declared with no params.
void cGameAnimMap_testResolve_impl(void* map) __asm__("cGameAnimMap_testResolve__Fv");
struct sAnimTable { void* anims[1]; };

/**
 * Loads the riders' basic animation file and registers its animations in the game anim map.
 *
 * Opens "data/char/anm.big" (FILESYS_addbigsync), reads "data/char/anm.big|data/char/basic.afl" into a new
 * "AdfDataSource" kept in the anim table cAnimDataBase_TheAnimDataBase, adds its animations to the map
 * cGameAnimMap::TheGameAnimMap as kind 0, resolves the map (cGameAnimMap_testResolve) and releases the archive handle
 * (FILESYS_delbigsync).
 */
void cAI::loadAnims()
{
    void* handle;
    int i;
    FILESYS_addbigsync("data/char/anm.big", 0, 100, &handle);
    for (i = 0; i < 1; i++)
    {
        cAdfDataSource* bank = new ("AdfDataSource", 0, 0) cAdfDataSource(kAnimBankName[i]);
        ((sAnimTable*)cAnimDataBase_TheAnimDataBase)->anims[(unsigned char)i] = bank;
        cGameAnimMap::TheGameAnimMap->addSource(i, bank);
    }
    cGameAnimMap_testResolve_impl(cGameAnimMap::TheGameAnimMap);
    FILESYS_delbigsync(handle, 100);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_finishRemotePlayer);
#ifdef SKIP_ASM
static inline bool aiRiderFar12B340(char* vr)
{
    cRider* r = (cRider*)vr;
    return r->mFinishTime >= 10.0f;
}

/**
 * Ends an online race for the remote player: the link races alone and an unfinished remote rider gets a DNF.
 *
 * Only in AIS_Race: sets the game link's mAlone (cGameComm_setFinishRaceAlone), then for each non-local player
 * (mIsLocal 0) returns at once if its mFinishTime is >= 10; otherwise ends the replay (cReplay_endReplay), sets
 * mDidNotFinish and calls cRider_doFinishEvent().
 */
void cAI::finishRemotePlayer()
{
    if (CurrentAIState == AIS_Race)
    {
        cGameComm_mGameComm->setFinishRaceAlone();
        for (int i = 0; i < NumberOfPlayersAllocated; i++)
        {
            cPlayer* rider = (cPlayer*)Players[i];
            cRider& playerRider = *rider;
            if (playerRider.mIsLocal == 0)
            {
                bool far = aiRiderFar12B340(((char*)&playerRider));
                if (far)
                {
                    return;
                }
                SSXApp->Game->Replay->endReplay();
                rider->mDidNotFinish = 1;
                rider->doFinishEvent();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_syncCheckSum);
#ifdef SKIP_ASM
/**
 * Builds the online sync checksum: one AIrand() draw plus every rider's cRider_syncCheckSum().
 *
 * The AIrand() call advances the shared AI random generator. cAI_onlineAICheck calls this every
 * 60 ticks of an online race.
 *
 * @return the sum (wrapping)
 */
int cAI::syncCheckSum()
{
    int sum = AIrand();
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        sum += Riders[i]->syncCheckSum();
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_applyPlayerRulesCustom);
#ifdef SKIP_ASM
struct sOptView_12B498
{
    tBEBraggingRights e[2];
    int f18;
};

// The unit declares cBERules_mRules later with its own type; bind this view by asm label.
extern sOptView_12B498 cBERules_mRules_12B498 __asm__("cBERules_mRules");

static inline int OptBit_12B498(sOptView_12B498* o, int b)
{
    return (o->f18 >> b) & 1;
}

/**
 * Applies the custom game rules (cBERules_mRules) to a newly created human player's rider.
 *
 * mBoostMode is 3 with global bit 3, 0 with global bit 0, 2 with the player's bit 5, else 1; then
 * cRider_initBoost(). Player bits: 3 full boost meter, 4 no Ubers (else global bit 1 allows them), 0 unk_B20
 * = 2 (faster wipeout recovery), 2 metrix +0x1C4 = 0.5, 1 mStatsIndex 1 offline (ranked online games always
 * get 8); global bit 4 sets mBoostSourceMask 2. mStartHandicap = cBERules_getPlayerStartDelaySecs(i); the player's second rule
 * word goes to metrix +0x1C8.
 *
 * @param obj  the new cPlayer (On Tour pPlayer)
 * @param i  the player index, 0 or 1, selecting the per-player rule entry (On Tour playerIndex)
 */
void cAI::applyPlayerRulesCustom(cPlayer* obj, int i)
{
    if (PC_HOOK_HANDLED(race_player_rules, this, obj, i)) // PC: humans past the two records (pc/net/race.cpp)
        return;
    int boostMode = 1;
    if (OptBit_12B498(&cBERules_mRules_12B498, 3))
        boostMode = 3;
    else if (OptBit_12B498(&cBERules_mRules_12B498, 0))
        boostMode = 0;
    else
        if ((cBERules_mRules_12B498.e[i].Flags >> 5) & 1) boostMode = 2;
    cRider& playerRider = *obj;
    playerRider.mBoostMode = boostMode;
    playerRider.initBoost();
    if ((cBERules_mRules_12B498.e[i].Flags >> 3) & 1)
        obj->mBoostMeterStart = 1.0f;
    if (OptBit_12B498(&cBERules_mRules_12B498, 4))
        obj->mBoostSourceMask = 2;
    if ((cBERules_mRules_12B498.e[i].Flags >> 4) & 1)
        obj->setUbersAllowed(0);
    else if (OptBit_12B498(&cBERules_mRules_12B498, 1))
        obj->setUbersAllowed(1);
    if (cBERules_mRules_12B498.e[i].Flags & 1)
        obj->mWipeoutRecoveryMode = 2;
    obj->mStartHandicap = cBERules_getPlayerStartDelaySecs(i);
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0)
    {
        if (cBENetworkInterface_networkOpt.bIsRankedGame != 0)
            obj->mStatsIndex = 8;
    }
    else if ((cBERules_mRules_12B498.e[i].Flags >> 1) & 1)
        obj->mStatsIndex = 1;
    cRiderMetrix* riderMetrix = obj->mMetrix;
    if ((cBERules_mRules_12B498.e[i].Flags >> 2) & 1)
        riderMetrix->mPointsMultiplier = 0.5f;
    riderMetrix->setInitialPointsTotal(cBERules_mRules_12B498.e[i].StartingPoints);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_applyComputerRulesCustom);
#ifdef SKIP_ASM
extern "C" int cBERules_getAIStartDelaySecs();


static inline int OptBit_0012B698(tBERuleOptionDB* o, int b)
{
    return ((*(int*)&o->MyRules) >> b) & 1;
}

/**
 * Applies the custom game rules (cBERules_mRules) to a newly created computer rider.
 *
 * Same boost-mode choice as for players, then cRider_initBoost(); global bit 4 sets mBoostSourceMask 2,
 * global bit 1 allows Ubers, and mStartHandicap = cBERules_getAIStartDelaySecs(). The per-player bits it reads (5: boost
 * mode 2, 3: full boost meter) are player 0's entry.
 *
 * @param rider  the new cComputer (On Tour pComputer)
 */
void cAI::applyComputerRulesCustom(cComputer* rider)
{
    int boostMode = 1;
    if (OptBit_0012B698(&cBERules_mRules, 3))
        boostMode = 3;
    else if (OptBit_0012B698(&cBERules_mRules, 0))
        boostMode = 0;
    else
        if ((cBERules_mRules.Bragging[0].Flags >> 5) & 1) boostMode = 2;
    cRider& computerRider = *rider;
    computerRider.mBoostMode = boostMode;
    computerRider.initBoost();
    if ((cBERules_mRules.Bragging[0].Flags >> 3) & 1)
        rider->mBoostMeterStart = 1.0f;
    if (OptBit_0012B698(&cBERules_mRules, 4))
        rider->mBoostSourceMask = 2;
    if (OptBit_0012B698(&cBERules_mRules, 1))
        rider->setUbersAllowed(1);
    rider->mStartHandicap = cBERules_getAIStartDelaySecs();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_updateOverlapList);
#ifdef SKIP_ASM
/**
 * Refreshes every allocated rider's overlap list with cRider_updateOverlapList().
 */
void cAI::updateOverlapList()
{
    int i;
    for (i = 0; i < NumberOfRidersAllocated; i++)
    {
        Riders[i]->updateOverlapList();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the AI's part of a replay frame: the 0x28-byte cAIState block, the riders and the render state.
 *
 * The block (states, ticks, timers, podium list) goes through the frame's virtual write (slot 1); then each
 * player's, computer's and actor's rider handler writes itself (handler vtable slot 2; mission riders are
 * skipped), and cRenderStateMan_writeToReplayFrame, probably the render-state manager's counterpart of
 * cRenderStateMan_readFromReplayFrame.
 *
 * @param frame  the replay frame (On Tour cReplayFramePtr)
 */
void cAI::writeToReplayFrame(cReplayFramePtr* frame)
{
    frame->write((const char*)&CurrentAIState, 40);
    for (int i = 0; i < NumberOfPlayersAllocated; i++)
    {
        Players[i]->mRiderHandler->writeToReplayFrame(frame);
    }
    for (int i = 0; i < NumberOfComputersAllocated; i++)
    {
        Computers[i]->mRiderHandler->writeToReplayFrame(frame);
    }
    for (int i = 0; i < NumberOfActorsAllocated; i++)
    {
        Actors[i]->mRiderHandler->writeToReplayFrame(frame);
    }
    cRenderStateMan::writeToReplayFrame(frame);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the AI's part of a replay frame back: the cAIState block, its handlers, the riders, the render state.
 *
 * After reading the 0x28-byte block (frame slot 2) it rebuilds the handler pointers from the restored ids: it
 * forces PreviousAIState to get PreviousAIStateHandler, then forces the current state back. Then each
 * player's, computer's and actor's rider handler reads itself (slot 3), followed by
 * cRenderStateMan_readFromReplayFrame().
 *
 * @param frame  the replay frame (On Tour cReplayFramePtr)
 */
void cAI::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&CurrentAIState, 40);
    int state = CurrentAIState;
    forceAIState(PreviousAIState);
    PreviousAIStateHandler = CurrentAIStateHandler;
    forceAIState(state);
    for (int i = 0; i < NumberOfPlayersAllocated; i++)
    {
        Players[i]->mRiderHandler->readFromReplayFrame(frame);
    }
    for (int i = 0; i < NumberOfComputersAllocated; i++)
    {
        Computers[i]->mRiderHandler->readFromReplayFrame(frame);
    }
    for (int i = 0; i < NumberOfActorsAllocated; i++)
    {
        Actors[i]->mRiderHandler->readFromReplayFrame(frame);
    }
    cRenderStateMan::readFromReplayFrame(frame);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_setPodiumActorList);
#ifdef SKIP_ASM
/**
 * Copies two character IDs into PodiumActorList.
 *
 * @param src  the two characters (eBECharacters) for the podium actors
 */
void cAI::setPodiumActorList(eBECharacters* src)
{
    int* dst = (int*)&PodiumActorList;
    for (int i = 0; i < 2; i++)
    {
        dst[i] = src[i];
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_getPodiumActorList);
#ifdef SKIP_ASM
/**
 * Copies PodiumActorList's two character IDs out.
 *
 * @param dst  receives the two podium actor characters (eBECharacters)
 */
void cAI::getPodiumActorList(int* dst)
{
    int* src = (int*)&PodiumActorList;
    for (int i = 0; i < 2; i++)
    {
        dst[i] = src[i];
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_onlineAICheck);
#ifdef SKIP_ASM
static inline bool riderOk_12BB20(cPlayer* player)
{
    return player->mFinishTime >= 0.0f;
}

/**
 * Keeps an online race in step: checksums the AI, ends the race on a timer and sends the periodic sync packet.
 *
 * Does nothing unless cBENetworkInterface_networkOpt.bIsNetworkGame. Every 60 AITicks it takes cAI_syncCheckSum. In the
 * race state (AIS_Race), or AIS_PreRace while the game's state ID has the same value (3), and only for game event
 * kGAMEEVENT_RACE or kGAMEEVENT_RIVALTIME (newRace.cGameEvent, cBENewRaceInterface::cGameEvent): while EndOfRaceTimer
 * is positive it counts down, and at 0 every player whose rider has not passed the finish line (mFinishTime < 0) is
 * marked did-not-finish (mDidNotFinish = 1) and finished with cRider_doFinishEvent, the replay is ended and the timer
 * goes back to -1.
 *
 * With no timer running, once a player has finished (and the game is neither ended remotely nor alone) before tick
 * 0xD32B, the timer starts at min(0xD3A4 - AITick, 7200); past tick 0xD3A3 the unfinished players are force-finished at
 * once (0xD3A4 ticks is about 15 minutes at 60 Hz). Finally, unless a replay is playing, every 60 ticks cGameComm_updateSyncPacket
 * (On Tour cGameComm::updateSyncPacket) sends the tick and checksum.
 */
void cAI::onlineAICheck()
{
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame == 0)
        return;
    int seed = 0;
    if (AITick % 60 == 0)
        seed = syncCheckSum();
    int st = CurrentAIState;
    if (st != AIS_Race) {
        if (st != AIS_PreRace)
            return;
        if (SSXApp->Game->mCurrentStateID != st)
            return;
    }
    cBE::getBE()->getInterface(0);
    signed char gameEvent = cBENewRaceInterface_newRace.cGameEvent;
    if (gameEvent == kGAMEEVENT_RACE || gameEvent == kGAMEEVENT_RIVALTIME) {
        int endTimer = EndOfRaceTimer;
        if (endTimer >= 0) {
            if (endTimer > 0) {
                endTimer--;
                EndOfRaceTimer = endTimer;
                if (endTimer <= 0) {
                    for (int i = 0; i < NumberOfPlayersAllocated; i++) {
                        bool ok = riderOk_12BB20(Players[i]);
                        if (!ok) {
                            Players[i]->mDidNotFinish = 1;
                            Players[i]->doFinishEvent();
                        }
                    }
                    SSXApp->Game->Replay->endReplay();
                    EndOfRaceTimer = -1;
                }
            }
        } else {
            if (AITick <= 54059 && isRaceFinished() == 0) {
                int n = NumberOfPlayersAllocated;
                for (int j = 0; j < n; j++) {
                    bool ok = riderOk_12BB20(Players[j]);
                    if (ok && cGameComm_mGameComm->mRemoteEndGame == 0 && cGameComm_mGameComm->mAlone == 0) {
                        int timeLeft = 54180 - AITick;
                        if (timeLeft > 7200) timeLeft = 7200;
                        EndOfRaceTimer = timeLeft;
                    }
                }
            }
            if (AITick > 54179 && isRaceFinished() == 0) {
                for (int i = 0; i < NumberOfPlayersAllocated; i++) {
                    bool ok = riderOk_12BB20(Players[i]);
                    if (!ok) {
                        Players[i]->mDidNotFinish = 1;
                        Players[i]->doFinishEvent();
                    }
                }
                SSXApp->Game->Replay->endReplay();
                EndOfRaceTimer = -1;
            }
        }
    }
    int replayState = *(int*)SSXApp->Game->Replay;
    int busy = replayState != 0 && replayState < 10;
    if (busy)
        return;
    if (AITick % 60 == 0)
        cGameComm_mGameComm->updateSyncPacket(AITick, seed);
}
#endif
