#include "common.h"
#include "pc_hook.h"
#include "vu0.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "ai/dangerman.h"
#include "ai/focusbox.h"
#include "ai/missionrider.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/adfdatasource.h"
#include "animation/animdatabase.h"
#include "animation/gameanimmap.h"
#include "be/be.h"
#include "be/beintnetwork.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "be/beintplayer.h"
#include "be/beintscore.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "ealib/filesys.h"
#include "input/input.h"
#include "input/padcache.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/inputsync.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "main/ssxappdtor.h"
#include "main/updaterate.h"
#include "online/gamecomm.h"
#include "path/pathsys.h"
#include "path/trackpath.h"
#include "render/ps2graphicsman.h"
#include "replay/frameptr.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "visualfx/cutscenetransitionman.h" // renderBoardTrails
#include "visualfx/renderstateman.h"

static inline cPathSys* PathSys() { return (cPathSys*)gPaths; }

// Five of the riders' inline functions: cRider::setRenderFlag, setSafeRenderTick, setViewIndex and
// setBoostMode, and cPlayer::setInput. The headers only declare them, for the copies at the end of EA's unit.
static inline void SetRenderFlag(cRider& rider, bool renderFlag)
{
    rider.mRenderFlag = renderFlag;
    rider.mSafeRenderTick = cRider::kSafeRenderTickUnset;
}

static inline void SetSafeRenderTick(cRider& rider, int safeRenderTick) { rider.mSafeRenderTick = safeRenderTick; }
static inline void SetViewIndex(cRider& rider, int viewIndex) { rider.mViewIndex = viewIndex; }

static inline void SetBoostMode(cRider& rider, int boostMode)
{
    rider.mBoostMode = boostMode;
    rider.initBoost();
}

static inline void SetInput(cPlayer* player, cInput* input, cPadDevice* device)
{
    player->Input = input;
    player->Pad = device;
}

//100%
INCLUDE_ASM("ai/ai", cAI_cAI);
#ifdef SKIP_ASM
cAI::cAI()
{
    cFocusMan*& focusMan = FocusMan; // retail has the member's address before the allocation
    focusMan = new ("FocusMan", 0, 0) cFocusMan;
    DangerMan = new ("DangerMan", 0, 0) cDangerMan(this);
    RaceRankType = AI_RR_None;
}
#endif

//100%
INCLUDE_ASM("ai/ai", _$_3cAI);
#ifdef SKIP_ASM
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
/** A new event: no riders but the players, and the game-init state. */
void cAI::init()
{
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
    CurrentAIState = AIS_Null;
    setAIState(AIS_GameInit);
    for (int i = 0; i < 6; i++)
        Riders[i] = 0;
    for (int i = 0; i < 1; i++)
        MissionRiders[i] = 0;
    for (int i = 0; i < 5; i++)
        Computers[i] = 0;
    loadAnims();
    InitPlayers();
    commonInit(true);
    for (int i = 0; i < 2; i++)
        PodiumActorList[i] = kCHAR_MOBY;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initAIRiders);
#ifdef SKIP_ASM
void cAI::initAIRiders()
{
    NumberOfActorsRequired = 0;
    if (NumberOfMissionRidersLoaded > 0)
        purgeMissionRiders();
    initComputerRiders();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initAIActors);
#ifdef SKIP_ASM
/** Makes the actors for the podium, which only the world circuit has. */
void cAI::initAIActors(int numberOfActors)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT) {
        NumberOfActorsRequired = numberOfActors;
        initComputerActors();
    }
}
#endif

extern "C" void* cAI_commonInit(cAI*, bool);

//100%
INCLUDE_ASM("ai/ai", cAI_resolveRace__FPv);
#ifdef SKIP_ASM
/** The next heat, or the event again: the players keep their totals. */
void cAI::resolveRace()
{
    commonInit(false);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initFreeride);
#ifdef SKIP_ASM
void cAI::initFreeride()
{
    commonInit(false);
    setRaceRankType(AI_RR_None);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_setRaceRankType);
#ifdef SKIP_ASM
void cAI::setRaceRankType(tRaceRankType type)
{
    RaceRankType = type;
    if (type == AI_RR_None) {
        for (int i = 0; i < NumberOfRidersAllocated; i++)
            Riders[i]->RaceRanking = 0;
    } else {
        for (int i = 0; i < NumberOfRidersAllocated; i++)
            Riders[i]->RaceRanking = i;
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_reinitMissionRiders);
#ifdef SKIP_ASM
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
/**
 * One tick of every rider that is on. The riders go through each step together, so that none sees another one's next
 * position before it has its own.
 */
void cAI::update()
{
    cRider* pRiders[8];
    cRiderHandler* pRiderHandlers[8];
    int nRiders = 0;
    int i;
    onlineAICheck();
    AIStateUpdate();
    UpdateGroupAI();
    if (NumberOfMissionRidersLoaded > 0 && NumberOfPlayersAllocated > 0) {
        cPlaybackMan* playbackMan = SSXApp->Game->PlaybackMan;
        if (playbackMan && playbackMan->isIdle()) {
            pRiders[nRiders++] = Players[0];
            cRider* focus = MissionRiders[0];
            focus->updateFocus();
        } else {
            pRiders[nRiders++] = Players[0];
            pRiders[nRiders++] = MissionRiders[0];
            cRider* focus = Players[0];
            focus->updateFocus();
        }
    } else {
        for (int i = 0; i < NumberOfPlayersAllocated; i++)
            pRiders[nRiders++] = Players[i];
        if (ComputerRidersActive) {
            for (int i = 0; i < NumberOfComputersAllocated; i++)
                pRiders[nRiders++] = Computers[i];
        }
        if (ComputerActorsActive) {
            for (int i = 0; i < NumberOfActorsAllocated; i++)
                pRiders[nRiders++] = Actors[i];
        }
    }
    if (cPauseState_Flags & 1) {
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplitPaused(); }
    } else {
        for (i = 0; i < nRiders; i++) pRiderHandlers[i] = pRiders[i]->mRiderHandler;
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit1(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit2(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit3(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit4(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit5(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit6(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit7(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit8(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit9(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit10(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit11(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplit12(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cBoardWakeFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cBoardSparkFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cBoardTrailFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cSpeedBoostFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cTrickBoostFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cAirStreamerFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cAngerFX::update(); }
        for (i = 0; i < nRiders; i++) {
            PC_HOOK(ai_rider, pRiders[i]);
            pRiderHandlers[i]->cPlayerIndicatorFX::update();
        }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cDynamicSprayFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cPunchFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiderHandlers[i]->cCheatFX::update(); }
        for (i = 0; i < nRiders; i++) { PC_HOOK(ai_rider, pRiders[i]); pRiders[i]->updateSplitMiscFX(); }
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
/** Poses every rider, for an event's first frame. */
void cAI::updateAnimation()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        Riders[i]->updateAnimation(1.0f);
        Riders[i]->updateSkeleton();
        Riders[i]->mAnimModel->buildSkelMatrices();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_render);
#ifdef SKIP_ASM
/** Draws the same riders that update moves, one kind of thing at a time. */
void cAI::render()
{
    cRider* pRiders[8];
    cRiderHandler* pRiderHandlers[8];
    int bRiderClip[8];
    cBoardTrailFX* trails[16];
    int nRiders;
    int i;

    for (nRiders = 0; nRiders < NumberOfRidersAllocated; nRiders++) {
        // A hidden rider may be deleted once the frames that still show it are out.
        if (Riders[nRiders]->mRenderFlag == 0 && Riders[nRiders]->mSafeRenderTick == cRider::kSafeRenderTickUnset)
            Riders[nRiders]->mSafeRenderTick = GrMan->getCurrentFrameCount() + 4;
    }
    nRiders = 0;
    if (NumberOfMissionRidersLoaded > 0 && NumberOfPlayersAllocated > 0) {
        cPlaybackMan* playbackMan = SSXApp->Game->PlaybackMan;
        if (playbackMan && playbackMan->isIdle())
            pRiders[nRiders++] = Players[0];
        else
            pRiders[nRiders++] = MissionRiders[0];
    } else {
        for (i = 0; i < NumberOfPlayersAllocated; i++)
            pRiders[nRiders++] = Players[i];
        if (ComputerRidersActive) {
            for (i = 0; i < NumberOfComputersAllocated; i++)
                pRiders[nRiders++] = Computers[i];
        }
        if (ComputerActorsActive) {
            for (i = 0; i < NumberOfActorsAllocated; i++)
                pRiders[nRiders++] = Actors[i];
        }
    }
    for (i = 0; i < nRiders; i++) {
        bRiderClip[i] = pRiders[i]->renderClip();
        pRiderHandlers[i] = pRiders[i]->mRiderHandler;
    }
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiders[i]->renderLights();
    }
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiders[i]->renderBody();
    }
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiders[i]->renderShadow();
    }
    for (i = 0; i < nRiders; i++)
        trails[i] = pRiderHandlers[i];
    renderBoardTrails((char**)trails, nRiders);
    for (i = 0; i < nRiders; i++)
        pRiderHandlers[i]->cPlayerIndicatorFX::render();
    for (i = 0; i < nRiders; i++)
        pRiderHandlers[i]->cCheatFX::render();
    for (i = 0; i < nRiders; i++)
        pRiderHandlers[i]->cBoardWakeFX::render();
    for (i = 0; i < nRiders; i++)
        pRiderHandlers[i]->cAirStreamerFX::render();
    for (i = 0; i < nRiders; i++)
        pRiderHandlers[i]->cSpeedBoostFX::render();
    for (i = 0; i < nRiders; i++)
        pRiderHandlers[i]->cTrickBoostFX::render();
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiderHandlers[i]->cBoardSparkFX::render();
    }
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiderHandlers[i]->cAngerFX::render();
    }
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiderHandlers[i]->cDynamicSprayFX::render();
    }
    for (i = 0; i < nRiders; i++) {
        if (bRiderClip[i])
            pRiderHandlers[i]->cPunchFX::render();
    }
    for (i = 0; i < nRiders; i++)
        pRiders[i]->renderAttachedEmitterFX();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_loadRiders);
#ifdef SKIP_ASM
/** Loads one rider a call, the next one that is not loaded. */
void cAI::loadRiders()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        if (!Riders[i]->isLoaded()) {
            cRider_loadRider(Riders[i]);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_restart);
#ifdef SKIP_ASM
void cAI::restart(tAIState state)
{
    FocusMan->reset();
    DangerMan->Reset();
    CurrentAIStateHandler = 0;
    CurrentAIState = AIS_Null;
    setAIState(state);
    commonInit(true);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_commonInit);
#ifdef SKIP_ASM
/** Back to the start for the computer and mission riders and, with shouldInitHuman, for the players and the clock. */
void cAI::commonInit(bool shouldInitHuman)
{
    InitGroupAI();
    AITick = 0;
    if (shouldInitHuman)
        EventTimerTick = 0;
    EndOfRaceTimer = -1;
    CountdownTicksLeft = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        if (Riders[i]->isComputer() || shouldInitHuman) {
            cBEScoreInterface::processRiderStats(i, &Riders[i]->mMetrix->Totals);
            Riders[i]->initAlways();
        }
    }
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++)
        MissionRiders[i]->initAlways();
}
#endif

//100%
INCLUDE_ASM("ai/ai", AITick);
#ifdef SKIP_ASM
extern "C" int AITick()
{
    return SSXApp->Game->AI->AITick;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_InitPlayers);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// A player's memory type goes in as an int, the other riders' as an unsigned.
void* operator new(unsigned int size, const char* name, int type, int headersize) __asm__("cMemMan_alloc");

/** Makes a rider for each human. Online, one of the two gets its input from the other machine. */
void cAI::InitPlayers()
{
    for (int k = kMaxPlayers - 1; k >= 0; k--)
        Players[k] = 0;
    int numRiders = 0;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int i = 0;
    int numPlayers = 0;
    cBENewPlayerInterface* playerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    SSXApp->BE->getInterface(kInt_Network);
    int numberOfHumanRiders = cBENewRaceInterface_newRace.iNumberHumans;
    for (; i < numberOfHumanRiders; i++) {
        int ctrlID = playerInt->getRiderCtrlID(i);
        cPlayer* player = new ("Player", (int)0x80000000, 0) cPlayer;
        Riders[i] = player;
        Riders[i]->mAIIndex = numRiders;
        Riders[i]->mViewIndex = numRiders;
        int mapNum = playerInt->getControllerMapping(numRiders);
        if (PC_HOOK_HANDLED(race_player_input, player, i, mapNum)) {
            // PC: a descriptor race's human past the app's two inputs has its own (pc/net/race.cpp)
        } else if (cBENetworkInterface_networkOpt.bIsNetworkGame) {
            if ((cBENetworkInterface_networkOpt.bIsHost && i != kGuestPlayer)
                || (!cBENetworkInterface_networkOpt.bIsHost && i != kHostPlayer)) {
                SSXApp->Inputs[ctrlID]->Map = SSXApp->InputMaps[mapNum];
                SetInput(player, SSXApp->Game->InputSync->createlocalinput(SSXApp->Inputs[ctrlID]),
                         PadCache->PadDevices[ctrlID]);
            } else {
                player->mIsLocal = 0;
                SetInput(player, SSXApp->Game->InputSync->createremoteinput(SSXApp->InputMaps[mapNum]), 0);
            }
        } else {
            SSXApp->Inputs[ctrlID]->Map = SSXApp->InputMaps[mapNum];
            SetInput(player, SSXApp->Inputs[ctrlID], PadCache->PadDevices[ctrlID]);
            Riders[i]->mViewIndex = numRiders;
        }
        player->addFocusBox();
        numPlayers++;
        player->addRiderMetrix();
        applyPlayerRulesCustom(player, i);
        player->BoostPowerBar = 0.0f;
        Riders[i]->initOnce(false);
        newRace->assignPlayer(numRiders, numRiders);
        numRiders++;
        Players[i] = player;
    }
    if (cBENetworkInterface_networkOpt.bIsNetworkGame) {
        if (cBENetworkInterface_networkOpt.bIsHost) {
            Players[kHostPlayer]->mViewIndex = 0;
            Players[kGuestPlayer]->mViewIndex = -2;
        } else {
            Players[kHostPlayer]->mViewIndex = -2;
            Players[kGuestPlayer]->mViewIndex = 0;
        }
    }
    PC_HOOK(race_players, this); // PC: other machines' humans are remote (pc/net/race.cpp)
    newRace->submit();
    NumberOfRidersAllocated = numRiders;
    NumberOfPlayersAllocated = numPlayers;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initMissionRiders);
#ifdef SKIP_ASM
/** Makes the rider that shows a mission: a player's rider whose input is a recording. */
void cAI::initMissionRiders()
{
    if (NumberOfMissionRidersLoaded > 0)
        return;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cPlaybackMan* playbackman = SSXApp->Game->PlaybackMan;
    int numRiders = NumberOfRidersAllocated;
    cMissionRider* player = new ("MissionRider", 0x80000000, 0) cMissionRider;
    SetInput(player, playbackman->Input, 0);
    player->mAnimModel->setScale(0.5f, 0.5f);
    cBEStatInterface* intStat = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    intStat->setStatLevel(numRiders, 5);
    Riders[numRiders] = player;
    Riders[numRiders]->mAIIndex = numRiders;
    Riders[numRiders]->mViewIndex = 0;
    player->addFocusBox();
    player->addRiderMetrix();
    Riders[numRiders]->initOnce(false);
    newRace->assignPlayer(numRiders, numRiders);
    numRiders++;
    MissionRiders[NumberOfMissionRidersLoaded] = player;
    NumberOfRidersAllocated = numRiders;
    NumberOfMissionRidersLoaded++;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initComputerRiders);
#ifdef SKIP_ASM
/** Makes the computer riders the race still lacks. */
void cAI::initComputerRiders()
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* playerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int numberOfAIRidersToLoad = cBENewRaceInterface_newRace.iNumberAI - NumberOfComputersAllocated;
    int numRiders = NumberOfRidersAllocated;
    for (int i = 0; i < numberOfAIRidersToLoad; i++) {
        int CurrentCharacter = playerInt->getRiderCharID(numRiders);
        cComputer* computer = new ("ComputerRider", 0x80000000, 0) cComputer(false);
        Riders[numRiders] = computer;
        Riders[numRiders]->mAIIndex = numRiders;
        playerInt->setRiderCtrlID(numRiders, -1);
        playerInt->setRiderCharID(numRiders, CurrentCharacter);
        playerInt->submit();
        SetViewIndex(*Riders[numRiders], -1);
        computer->addRiderMetrix();
        computer->setAttributeLevels();
        computer->updateRiderDifficulty();
        applyComputerRulesCustom(computer);
        newRace->assignPlayer(numRiders, numRiders);
        Computers[NumberOfComputersAllocated] = computer;
        NumberOfComputersAllocated++;
        numRiders++;
    }
    newRace->submit();
    playerInt->submit();
    NumberOfRidersAllocated = numRiders;
    IsAIReadyToRace = 1;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_initComputerActors);
#ifdef SKIP_ASM
/** Makes the actors still lacking, with the characters of PodiumActorList: two at most, though nothing checks it. */
void cAI::initComputerActors()
{
    cBENewPlayerInterface* playerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int numberOfAIRidersToLoad = NumberOfActorsRequired - NumberOfActorsAllocated;
    int numRiders = NumberOfRidersAllocated;
    for (int i = 0; i < numberOfAIRidersToLoad; i++) {
        int CurrentCharacter = PodiumActorList[NumberOfActorsAllocated];
        cComputer* actor = new ("ComputerActorRider", 0x80000000, 0) cComputer(true);
        Riders[numRiders] = actor;
        Riders[numRiders]->mAIIndex = numRiders;
        playerInt->setRiderCtrlID(numRiders, -1);
        playerInt->setRiderCharID(numRiders, CurrentCharacter);
        playerInt->setRiderCheatCharID(numRiders, 0);
        playerInt->submit();
        SetViewIndex(*Riders[numRiders], -1);
        actor->addRiderMetrix();
        Actors[NumberOfActorsAllocated] = actor;
        NumberOfActorsAllocated++;
        numRiders++;
    }
    playerInt->submit();
    NumberOfRidersAllocated = numRiders;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isAILoadedAndReady);
#ifdef SKIP_ASM
/** Whether no rider is still loading. */
int cAI::isAILoadedAndReady()
{
    int IsReady = 1;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        if (!Riders[i]->isLoaded())
            IsReady = 0;
    }
    return IsReady;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isRiderCharacterRanked);
#ifdef SKIP_ASM
/** Whether the rider's character is among the first six of the game mode's ranking. */
int cAI::isRiderCharacterRanked(int RiderID)
{
    int CharacterType = SSXApp->GameModeMan->iCharacters[RiderID];
    int result = 0;
    for (int i = 0; i < 6; i++) {
        if (CharacterType == cGameModeMan::iCharRank[i])
            result = 1;
    }
    return result;
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_hasRaceStarted);
#ifdef SKIP_ASM
/** Nothing calls it. */
bool cAI::hasRaceStarted()
{
    return CurrentAIState == AIS_Race;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isRaceFinished);
#ifdef SKIP_ASM
/** Whether every player is past the finish line; the computer riders don't count. */
bool cAI::isRaceFinished()
{
    for (int i = 0; i < NumberOfPlayersAllocated; i++) {
        bool isFinished = Players[i]->mFinishTime >= 0.0f;
        // PC: online, a rider whose player is gone (pc/net/leaver.cpp)
        if (!isFinished && !PC_HOOK_HANDLED(net_leaver_out, i))
            return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_swaploadPathFile);
#ifdef SKIP_ASM
void cAI::swaploadPathFile(const char* filename)
{
    PathSys()->purgePaths();
    PathSys()->loadPaths(filename);
    for (int i = 0; i < NumberOfRidersAllocated; i++)
        Riders[i]->initPath(false);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_swaploadInjectedPathFile);
#ifdef SKIP_ASM
/**
 * Takes the path file that came with a world section, if it is the right one. A hub has three: 1 for the time
 * challenges and peak 3's points event, 2 for the points challenges, and one for everything else. The pieces between
 * the hubs have none.
 */
bool cAI::swaploadInjectedPathFile(unsigned int uiSectionID, unsigned int uiUID, char* data)
{
    int sectionID = SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(uiSectionID);
    if (PC_HOOK_HANDLED(freeroam_paths, sectionID)) // PC: a multi-rider free ride keeps its start's paths (pc/net)
        return false;
    cBE::getBE()->getInterface(kInt_Newrace);
    bool isHub = sectionID >= kSECTION_HUB_A && sectionID <= kSECTION_HUB_E;
    if (isHub && (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE
                  || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_POINTS_PEAK3)) {
        if (uiUID != 1)
            return false;
    } else if (isHub && cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_PNTSCHALLENGE) {
        if (uiUID != 2)
            return false;
    } else if (uiUID == 1 || uiUID == 2) {
        return false;
    }
    if (sectionID <= kSECTION_HUB_E) {
        if (PC_HOOK_HANDLED(marathon_paths, sectionID, data)) // PC: a Marathon run keeps each location's (pc/net)
            return true;
        PathSys()->purgePaths();
        PathSys()->loadInjectedPaths(data);
        if (SSXApp->Game->AI == 0)
            return true;
        for (int i = 0; i < NumberOfRidersAllocated; i++)
            Riders[i]->initPath(false);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_removeInjectedFile);
#ifdef SKIP_ASM
void cAI::removeInjectedFile(unsigned int uiSectionID)
{
    if (SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(uiSectionID) <= kSECTION_HUB_E)
        PathSys()->removeInjectedPathFile();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isPathFileLoaded);
#ifdef SKIP_ASM
/** Nothing calls it. */
int cAI::isPathFileLoaded()
{
    return PathSys()->isPathfileLoaded();
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_reinitRiderPaths);
#ifdef SKIP_ASM
/** Nothing calls it. */
void cAI::reinitRiderPaths()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
        Riders[i]->initPath(false);
}
#endif
//100%
INCLUDE_ASM("ai/ai", func_0012A558);
#ifdef SKIP_ASM
/** Nothing calls it. */
extern "C" void func_0012A558()
{
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_teleportRiderToEnd);
#ifdef SKIP_ASM
/** Puts a rider, or with -1 all of them, 1000 before the finish line. Nothing calls it. */
void cAI::teleportRiderToEnd(int rider)
{
    const int kAllRiders = -1;
    int NumberOfTrackPaths = PathSys()->NumTrackPaths;
    for (int i = 0; i < NumberOfTrackPaths; i++) {
        cTrackPath* CurrentTrackPath = PathSys()->getTrackPath(i);
        float FinishDistance = cTrackPath::getFinishLineParam(CurrentTrackPath);
        if (FinishDistance != -1.0f) {
            float TeleportOffset = FinishDistance - 1000.0f;
            if (TeleportOffset < 0.0f)
                TeleportOffset = 0.0f;
            t4Vector DestinationPosition = CurrentTrackPath->getPathPos(FinishDistance);
            t4Vector EarlyPosition = CurrentTrackPath->getPathPos(TeleportOffset);
            for (int j = 0; j < NumberOfRidersAllocated; j++) {
                if (rider == kAllRiders || rider == j) {
                    Riders[j]->setControlState(0);
                    Riders[j]->setMotionState(0);
                    t4Vector PlayerHeading = Vec4SubNoClobber(DestinationPosition, EarlyPosition);
                    float len = Vec4Length(PlayerHeading);
                    if (len > 1.0f)
                        Vec4DivInPlaceNoClobber(PlayerHeading, len);
                    else
                        PlayerHeading = Riders[j]->getFront();
                    Riders[j]->putAt(EarlyPosition, (const float*)&PlayerHeading, 0.0f, 5);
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
/**
 * Puts the first riders in a row before the finish line, 1000 apart, each with a minute's penalty more than the one
 * ahead. Nothing calls it.
 */
void cAI::teleportRiderToEndInPosition(int position)
{
    int NumberOfTrackPaths = PathSys()->NumTrackPaths;
    for (int i = 0; i < NumberOfTrackPaths; i++) {
        cTrackPath* CurrentTrackPath = PathSys()->getTrackPath(i);
        float FinishDistance = cTrackPath::getFinishLineParam(CurrentTrackPath);
        if (FinishDistance != -1.0f) {
            for (int j = 0; j < NumberOfRidersAllocated; j++) {
                if (position == 0)
                    return;
                float TeleportOffset = FinishDistance - (float)position-- * 1000.0f;
                if (TeleportOffset < 0.0f)
                    TeleportOffset = 0.0f;
                t4Vector DestinationPosition = CurrentTrackPath->getPathPos(FinishDistance);
                t4Vector EarlyPosition = CurrentTrackPath->getPathPos(TeleportOffset);
                Riders[j]->setControlState(0);
                Riders[j]->setMotionState(0);
                Riders[j]->mPenaltyTicks = position * (60 * kFrameUpdateHz) + 60 * kFrameUpdateHz;
                t4Vector PlayerHeading = Vec4SubNoClobber(DestinationPosition, EarlyPosition);
                float len = Vec4Length(PlayerHeading);
                if (len > 1.0f)
                    Vec4DivInPlaceNoClobber(PlayerHeading, len);
                else
                    PlayerHeading = Riders[j]->getFront();
                Riders[j]->putAt(EarlyPosition, (const float*)&PlayerHeading, 0.0f, 5);
            }
            return;
        }
    }
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeExpiredRiders);
#ifdef SKIP_ASM
/** prepareToPurgeComputerRiders for the riders whose character is ranked. Nothing calls it. */
void cAI::prepareToPurgeExpiredRiders()
{
    for (int i = 0; i < NumberOfComputersAllocated; i++) {
        if (Computers[i]->mRenderFlag) {
            if (isRiderCharacterRanked(Computers[i]->getAIIndex())) {
                SetRenderFlag(*Computers[i], false);
                SetSafeRenderTick(*Computers[i], GrMan->getCurrentFrameCount() + 4);
            }
        }
    }
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeExpiredRiders);
#ifdef SKIP_ASM
/** Nothing calls it. */
int cAI::isReadyToPurgeExpiredRiders()
{
    int Ready = 1;
    for (int i = 0; i < NumberOfComputersAllocated; i++) {
        if (!Computers[i]->isSafeToDelete()) {
            if (isRiderCharacterRanked(Computers[i]->getAIIndex()))
                Ready = 0;
        }
    }
    return Ready;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeComputerRiders);
#ifdef SKIP_ASM
/** Hides them; isReadyToPurgeComputerRiders is true once the frames that still show them are out. */
void cAI::prepareToPurgeComputerRiders()
{
    ComputerRidersActive = 0;
    for (int i = 0; i < NumberOfComputersAllocated; i++) {
        if (Computers[i]->mRenderFlag) {
            SetRenderFlag(*Computers[i], false);
            SetSafeRenderTick(*Computers[i], GrMan->getCurrentFrameCount() + 4);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeComputerRiders);
#ifdef SKIP_ASM
int cAI::isReadyToPurgeComputerRiders()
{
    int Ready = 1;
    for (int i = 0; i < NumberOfComputersAllocated; i++) {
        if (!Computers[i]->isSafeToDelete())
            Ready = 0;
    }
    return Ready;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeComputerActors);
#ifdef SKIP_ASM
void cAI::prepareToPurgeComputerActors()
{
    ComputerActorsActive = 0;
    for (int i = 0; i < NumberOfActorsAllocated; i++) {
        if (Actors[i]->mRenderFlag) {
            SetRenderFlag(*Actors[i], false);
            SetSafeRenderTick(*Actors[i], GrMan->getCurrentFrameCount() + 4);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeComputerActors);
#ifdef SKIP_ASM
int cAI::isReadyToPurgeComputerActors()
{
    int Ready = 1;
    for (int i = 0; i < NumberOfActorsAllocated; i++) {
        if (!Actors[i]->isSafeToDelete())
            Ready = 0;
    }
    return Ready;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_prepareToPurgeMissionRiders);
#ifdef SKIP_ASM
void cAI::prepareToPurgeMissionRiders()
{
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++) {
        if (MissionRiders[i]->mRenderFlag)
            SetRenderFlag(*MissionRiders[i], false);
    }
}
#endif
//100%
INCLUDE_ASM("ai/ai", cAI_isReadyToPurgeMissionRiders);
#ifdef SKIP_ASM
int cAI::isReadyToPurgeMissionRiders()
{
    int Ready = 1;
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++) {
        if (!MissionRiders[i]->isSafeToDelete())
            Ready = 0;
    }
    return Ready;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_purgeComputerRiders);
#ifdef SKIP_ASM
// The purge functions leave the deleted riders' pointers in Riders: only its count shrinks.
void cAI::purgeComputerRiders()
{
    for (int i = 0; i < NumberOfComputersAllocated; i++) {
        delete Computers[i];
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
void cAI::purgeComputerActors()
{
    for (int i = 0; i < NumberOfActorsAllocated; i++) {
        delete Actors[i];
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
void cAI::purgeMissionRiders()
{
    for (int i = 0; i < NumberOfMissionRidersLoaded; i++) {
        delete MissionRiders[i];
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
void cAI::cleanupActors()
{
    purgeComputerActors();
    RefreshGroupAI();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ai", cAI_cleanupAfterRace);
#ifdef SKIP_ASM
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
/** Saves what the riders have scored and deletes them all. */
void cAI::shutdown()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
        cBEScoreInterface::processRiderStats(i, &Riders[i]->mMetrix->Totals);
    for (int i = 0; i < NumberOfPlayersAllocated; i++) {
        delete Players[i];
        Players[i] = 0;
    }
    purgeMissionRiders();
    purgeComputerRiders();
    purgeComputerActors();
    NumberOfPlayersAllocated = 0;
    NumberOfRidersAllocated = 0;
    purgeAnims();
    RaceRankType = AI_RR_None;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_resetRidersStatTotals);
#ifdef SKIP_ASM
void cAI::resetRidersStatTotals()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        cBEScoreInterface::processRiderStats(i, &Riders[i]->mMetrix->Totals);
        Riders[i]->mMetrix->resetTotals();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_purgeAnims);
#ifdef SKIP_ASM
void cAI::purgeAnims()
{
    for (int bankNum = 0; bankNum < 1; bankNum++) {
        cAdfDataSource* bank = cAnimDataBase_TheAnimDataBase->getSource(bankNum);
        if (bank) {
            cGameAnimMap::TheGameAnimMap->remSource(bank);
            cAnimDataBase_TheAnimDataBase->removeSource(bankNum);
            delete bank;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_loadAnims);
#ifdef SKIP_ASM
/** Loads the animations all riders share. */
void cAI::loadAnims()
{
    int anmHandle;
    FILESYS_addbigsync("data/char/anm.big", 0, 100, &anmHandle);
    for (int bankNum = 0; bankNum < 1; bankNum++) {
        cAdfDataSource* bank = new ("AdfDataSource", 0, 0) cAdfDataSource(kAnimBankName[bankNum]);
        cAnimDataBase_TheAnimDataBase->addSource(bankNum, bank);
        cGameAnimMap::TheGameAnimMap->addSource(bankNum, bank);
    }
    cGameAnimMap::TheGameAnimMap->testResolve();
    FILESYS_delbigsync(anmHandle, 100);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_finishRemotePlayer);
#ifdef SKIP_ASM
/** The other machine is gone: its rider, if still under way, does not finish. */
void cAI::finishRemotePlayer()
{
    if (CurrentAIState == AIS_Race) {
        cGameComm_mGameComm->setFinishRaceAlone();
        for (int i = 0; i < NumberOfPlayersAllocated; i++) {
            cPlayer* player = Players[i];
            if (!player->mIsLocal) {
                bool isFinished = player->mFinishTime >= 10.0f;
                if (isFinished)
                    return;
                SSXApp->Game->Replay->endReplay();
                player->mDidNotFinish = 1;
                player->doFinishEvent();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_syncCheckSum);
#ifdef SKIP_ASM
/** Differs between two machines once their races do. Takes a number from the riders' random stream, too. */
unsigned int cAI::syncCheckSum()
{
    unsigned int checkSum = AIrand();
    for (int i = 0; i < NumberOfRidersAllocated; i++)
        checkSum += Riders[i]->syncCheckSum();
    return checkSum;
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_applyPlayerRulesCustom);
#ifdef SKIP_ASM
/** The race's rules and the player's own handicaps, for a new player. */
void cAI::applyPlayerRulesCustom(cPlayer* pPlayer, int playerIndex)
{
    // PC: humans past the two records (pc/net/race.cpp)
    if (PC_HOOK_HANDLED(race_player_rules, this, pPlayer, playerIndex))
        return;
    int boostMode = kBOOST_Normal;
    if (cBERules_mRules.getNoBoost())
        boostMode = kBOOST_Off;
    else if (cBERules_mRules.getUnlimitedBoost())
        boostMode = kBOOST_Unlimited;
    else if (cBERules_mRules.getLooseAdrenalin(playerIndex))
        boostMode = kBOOST_ExtraLeaky;
    SetBoostMode(*pPlayer, boostMode);
    if (cBERules_mRules.getStartFullBoost(playerIndex))
        pPlayer->mBoostMeterStart = 1.0f;
    if (cBERules_mRules.getKOBoostOnly())
        pPlayer->mBoostSourceMask = 2;
    if (cBERules_mRules.getNoUberTricks(playerIndex))
        pPlayer->setUbersAllowed(0);
    else if (cBERules_mRules.getNoUberRails())
        pPlayer->setUbersAllowed(1);
    if (cBERules_mRules.getFastRecovery(playerIndex))
        pPlayer->mWipeoutRecoveryMode = kWRM_Faster;
    pPlayer->mStartHandicap = cBERules_getPlayerStartDelaySecs(playerIndex);
    SSXApp->BE->getInterface(kInt_Network);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame) {
        if (cBENetworkInterface_networkOpt.bIsRankedGame)
            pPlayer->mStatsIndex = 8;
    } else if (cBERules_mRules.getLevel1Character(playerIndex)) {
        pPlayer->mStatsIndex = 1;
    }
    cRiderMetrix* pRiderMetrix = pPlayer->mMetrix;
    if (cBERules_mRules.getHalfPoints(playerIndex))
        pRiderMetrix->mPointsMultiplier = 0.5f;
    pRiderMetrix->setInitialPointsTotal(cBERules_mRules.Bragging[playerIndex].StartingPoints);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_applyComputerRulesCustom);
#ifdef SKIP_ASM
/** The race's rules for a new computer rider, which shares the first player's handicaps for boost. */
void cAI::applyComputerRulesCustom(cComputer* pComputer)
{
    int boostMode = kBOOST_Normal;
    if (cBERules_mRules.getNoBoost())
        boostMode = kBOOST_Off;
    else if (cBERules_mRules.getUnlimitedBoost())
        boostMode = kBOOST_Unlimited;
    else if (cBERules_mRules.getLooseAdrenalin(0))
        boostMode = kBOOST_ExtraLeaky;
    SetBoostMode(*pComputer, boostMode);
    if (cBERules_mRules.getStartFullBoost(0))
        pComputer->mBoostMeterStart = 1.0f;
    if (cBERules_mRules.getKOBoostOnly())
        pComputer->mBoostSourceMask = 2;
    if (cBERules_mRules.getNoUberRails())
        pComputer->setUbersAllowed(1);
    pComputer->mStartHandicap = cBERules_getAIStartDelaySecs();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_updateOverlapList);
#ifdef SKIP_ASM
void cAI::updateOverlapList()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++)
        Riders[i]->updateOverlapList();
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_writeToReplayFrame);
#ifdef SKIP_ASM
void cAI::writeToReplayFrame(cReplayFramePtr* data)
{
    cAIState* aiState = this;
    data->write((const char*)aiState, sizeof(cAIState));
    for (int i = 0; i < NumberOfPlayersAllocated; i++)
        Players[i]->mRiderHandler->writeToReplayFrame(data);
    for (int i = 0; i < NumberOfComputersAllocated; i++)
        Computers[i]->mRiderHandler->writeToReplayFrame(data);
    for (int i = 0; i < NumberOfActorsAllocated; i++)
        Actors[i]->mRiderHandler->writeToReplayFrame(data);
    cRenderStateMan::writeToReplayFrame(data);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_readFromReplayFrame);
#ifdef SKIP_ASM
/** Reads back what writeToReplayFrame wrote; the state handlers come from the states' numbers. */
void cAI::readFromReplayFrame(cReplayFramePtr* data)
{
    cAIState* aiState = this;
    data->read((char*)aiState, sizeof(cAIState));
    tAIState state = CurrentAIState;
    forceAIState(PreviousAIState);
    PreviousAIStateHandler = CurrentAIStateHandler;
    forceAIState(state);
    for (int i = 0; i < NumberOfPlayersAllocated; i++)
        Players[i]->mRiderHandler->readFromReplayFrame(data);
    for (int i = 0; i < NumberOfComputersAllocated; i++)
        Computers[i]->mRiderHandler->readFromReplayFrame(data);
    for (int i = 0; i < NumberOfActorsAllocated; i++)
        Actors[i]->mRiderHandler->readFromReplayFrame(data);
    cRenderStateMan::readFromReplayFrame(data);
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_setPodiumActorList);
#ifdef SKIP_ASM
void cAI::setPodiumActorList(eBECharacters* list)
{
    for (int i = 0; i < 2; i++)
        PodiumActorList[i] = list[i];
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_getPodiumActorList);
#ifdef SKIP_ASM
void cAI::getPodiumActorList(int* list)
{
    for (int i = 0; i < 2; i++)
        list[i] = PodiumActorList[i];
}
#endif

//100%
INCLUDE_ASM("ai/ai", cAI_onlineAICheck);
#ifdef SKIP_ASM
/**
 * An online race's rules. Once one player is home the others have two minutes left, and nobody has more than 15 minutes
 * in all; who is still under way then does not finish. Every second the two machines compare a checksum.
 */
void cAI::onlineAICheck()
{
    const int kMaxRaceTicks = 54180;                            // 15 minutes, and 3 seconds of countdown
    const int kEndOfRaceTicks = 2 * 60 * kFrameUpdateHz;

    SSXApp->BE->getInterface(kInt_Network);
    if (!cBENetworkInterface_networkOpt.bIsNetworkGame)
        return;
    unsigned int checksum = 0;
    if (AITick % kFrameUpdateHz == 0)
        checksum = syncCheckSum();
    int state = CurrentAIState;
    if (state != AIS_Race) {
        if (state != AIS_PreRace)
            return;
        if (SSXApp->Game->mCurrentStateID != state) // kGFSM_Gate, which is 3 as well
            return;
    }
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RACE
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME) {
        if (EndOfRaceTimer >= 0) {
            if (EndOfRaceTimer > 0) {
                EndOfRaceTimer--;
                if (EndOfRaceTimer <= 0) {
                    for (int i = 0; i < NumberOfPlayersAllocated; i++) {
                        bool isFinished = Players[i]->mFinishTime >= 0.0f;
                        if (!isFinished) {
                            Players[i]->mDidNotFinish = 1;
                            Players[i]->doFinishEvent();
                        }
                    }
                    SSXApp->Game->Replay->endReplay();
                    EndOfRaceTimer = -1;
                }
            }
        } else {
            if (AITick < kMaxRaceTicks - 2 * kFrameUpdateHz && !isRaceFinished()) {
                int numPlayers = NumberOfPlayersAllocated;
                for (int i = 0; i < numPlayers; i++) {
                    bool isFinished = Players[i]->mFinishTime >= 0.0f;
                    if (isFinished && !cGameComm_mGameComm->mRemoteEndGame && !cGameComm_mGameComm->mAlone) {
                        int ticksLeft = kMaxRaceTicks - AITick;
                        if (ticksLeft > kEndOfRaceTicks)
                            ticksLeft = kEndOfRaceTicks;
                        EndOfRaceTimer = ticksLeft;
                    }
                }
            }
            if (AITick >= kMaxRaceTicks && !isRaceFinished()) {
                for (int i = 0; i < NumberOfPlayersAllocated; i++) {
                    bool isFinished = Players[i]->mFinishTime >= 0.0f;
                    if (!isFinished) {
                        Players[i]->mDidNotFinish = 1;
                        Players[i]->doFinishEvent();
                    }
                }
                SSXApp->Game->Replay->endReplay();
                EndOfRaceTimer = -1;
            }
        }
    }
    if (SSXApp->Game->Replay->isPlayback())
        return;
    if (AITick % kFrameUpdateHz == 0)
        cGameComm_mGameComm->updateSyncPacket(AITick, checksum);
}
#endif
