#include "common.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "pc_hook.h"
#include "be/be.h"
#include "be/beintreward.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "libc.h"

//100%
INCLUDE_ASM("main/gamemode", GMsrand);
#ifdef SKIP_ASM
/** The game's own random numbers: online both machines start them from one seed, so that they see the same event. */
extern "C" void GMsrand(uint seed)
{
    cBxPseudoRng_Seed(GMrandom, seed);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", GMrand);
#ifdef SKIP_ASM
extern "C" uint GMrand(void)
{
    return cBxPseudoRng_NextInt(GMrandom);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", getGM__12cGameModeMan);
#ifdef SKIP_ASM
#define CREATE_HANDLER(index, handler)      \
    if (aHandler[index] == 0)               \
        aHandler[index] = new ("GM Handler", 0, 0) handler

/** The manager; the first call builds it and a handler for each kind of event. */
cGameModeMan* cGameModeMan::getGM()
{
    if (instance == 0) {
        instance = (cGameModeMan*)cMemMan_alloc(sizeof(cGameModeMan), "GameModeMan", 0, 0);
        memset(aHandler, 0, sizeof(aHandler));
        // An event a line; some share a handler.
        CREATE_HANDLER(kHANDLER_BIGAIR, cGMBigAirHandler);
        CREATE_HANDLER(kHANDLER_BIGAIR, cGMBigAirHandler);
        CREATE_HANDLER(kHANDLER_BIGAIR, cGMBigAirHandler);
        CREATE_HANDLER(kHANDLER_RACE, cGMRaceHandler);
        CREATE_HANDLER(kHANDLER_FREERIDE, cGMFreerideHandler);
        CREATE_HANDLER(kHANDLER_RIVALTIME, cGMRivalTimeHandler);
        CREATE_HANDLER(kHANDLER_TIME, cGMTimeHandler);
        CREATE_HANDLER(kHANDLER_TIME, cGMTimeHandler);
        CREATE_HANDLER(kHANDLER_TIME, cGMTimeHandler);
        CREATE_HANDLER(kHANDLER_RIVALPOINT, cGMRivalPointHandler);
        CREATE_HANDLER(kHANDLER_POINT, cGMPointHandler);
        CREATE_HANDLER(kHANDLER_POINT, cGMPointHandler);
        CREATE_HANDLER(kHANDLER_POINT, cGMPointHandler);
        CREATE_HANDLER(kHANDLER_MPRACE, cGMMPRaceHandler);
        CREATE_HANDLER(kHANDLER_MPSLOPE, cGMMPSlopeHandler);
        CREATE_HANDLER(kHANDLER_MPSLOPE, cGMMPSlopeHandler);
        CREATE_HANDLER(kHANDLER_MPSLOPE, cGMMPSlopeHandler);
        CREATE_HANDLER(kHANDLER_RIVALTIME, cGMRivalTimeHandler);
        CREATE_HANDLER(kHANDLER_RIVALPOINT, cGMRivalPointHandler);
        cGameModeHandler_pManager = instance;
        instance->iCurrentGameEvent = -1;
        instance->iHeatNum = 0;
        instance->iCurrModeHandler = 0;
        instance->unk_80 = 0;
    }
    return instance;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", purgeGM__12cGameModeMan);
#ifdef SKIP_ASM
void cGameModeMan::purgeGM()
{
    for (int i = 0; i < kHANDLER_NUM; i++)
        delete aHandler[i];
    if (instance != 0)
        delete instance;
    instance = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", initGameMode__12cGameModeMani);
#ifdef SKIP_ASM
/** Puts the old event's rules away and picks the handler of the new one, by whether friends play it together. */
void cGameModeMan::initGameMode(int iBEGameEvent)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    aHandler[iCurrModeHandler]->purge();
    iCurrentGameEvent = iBEGameEvent;
    iCurrentGamePath = cBENewRaceInterface_newRace.cGamePath;
    if (iCurrentGamePath == kGAMEPATH_MULTIPLAYER) {
        switch (iBEGameEvent) {
        case kGAMEEVENT_RACE: iCurrModeHandler = kHANDLER_MPRACE; break;
        case kGAMEEVENT_SLOPESTYLE: iCurrModeHandler = kHANDLER_MPSLOPE; break;
        case kGAMEEVENT_BIGAIR: iCurrModeHandler = kHANDLER_MPSLOPE; break;
        case kGAMEEVENT_SUPERPIPE: iCurrModeHandler = kHANDLER_MPSLOPE; break;
        case kGAMEEVENT_RIVALTIME: iCurrModeHandler = kHANDLER_RIVALTIME; break;
        case kGAMEEVENT_RIVALPOINTS: iCurrModeHandler = kHANDLER_RIVALPOINT; break;
        default: iCurrModeHandler = kHANDLER_MPRACE; break;
        }
    } else {
        switch (iBEGameEvent) {
        case kGAMEEVENT_SLOPESTYLE:
        case kGAMEEVENT_SUPERPIPE:
        case kGAMEEVENT_BIGAIR:
            iCurrModeHandler = kHANDLER_BIGAIR;
            break;
        case kGAMEEVENT_RACE: iCurrModeHandler = kHANDLER_RACE; break;
        case kGAMEEVENT_FREERIDE: iCurrModeHandler = kHANDLER_FREERIDE; break;
        case kGAMEEVENT_RIVALTIME: iCurrModeHandler = kHANDLER_RIVALTIME; break;
        case kGAMEEVENT_TIME_PEAK1: iCurrModeHandler = kHANDLER_TIME; break;
        case kGAMEEVENT_TIME_PEAK2: iCurrModeHandler = kHANDLER_TIME; break;
        case kGAMEEVENT_TIME_PEAK3: iCurrModeHandler = kHANDLER_TIME; break;
        case kGAMEEVENT_RIVALPOINTS: iCurrModeHandler = kHANDLER_RIVALPOINT; break;
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3:
            iCurrModeHandler = kHANDLER_POINT;
            break;
        }
    }
    bIsEventDone = true;
    restartHeat();
}
#endif

//100%
INCLUDE_ASM("main/gamemode", clearRanking__12cGameModeMani);
#ifdef SKIP_ASM
void cGameModeMan::clearRanking(int iRider)
{
    iRanking[iRider] = -1;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", restartHeat__12cGameModeMan);
#ifdef SKIP_ASM
/** Starts the heat iNextHeat names; that is the current one again when it has just been lost. */
void cGameModeMan::restartHeat()
{
    aHandler[iCurrModeHandler]->init();
    for (int i = 5; i >= 0; i--)
        bGiveUp[i] = false;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", restorePreviousHeat__12cGameModeMan);
#ifdef SKIP_ASM
/** Takes back what the finish decided: the heat will be ridden again. */
int cGameModeMan::restorePreviousHeat()
{
    return iNextHeat = iRestoreHeat;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_raceFinish);
#ifdef SKIP_ASM
/** A rider has finished (or never will): the event's handler decides what that means, the back end keeps the result. */
void cGameModeMan::raceFinish(int iRider, const tRiderStats* pRiderStats)
{
    cGameModeHandler* handler = aHandler[iCurrModeHandler];
    if (!PC_HOOK_HANDLED(career_coop_event_finish, iRider) // PC: co-op Freestyle, rivals, peak runs (pc/ctm)
        && !PC_HOOK_HANDLED(net_leaver_finish, iRider)) // PC: online, only gone players' riders out (pc/net/leaver.cpp)
        handler->raceFinish(iRider);
    PC_HOOK(net_event_finish, iRider); // PC: online: the backcountry Jam's places; a Race's non-finishers last (pc/net)
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (newRace->getLocation()->locationID < kLOCATION_HUB_A && !SSXApp->Game->Replay->isPlayback()) {
        cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
        unsigned int riderScore = uiFinalScores[iRider];
        PC_HOOK(career_coop_score, iRider, &riderScore); // PC: co-op Freestyle: each rider's own score (pc/ctm)
        score->processEventRiderStats(iRider, pRiderStats, riderScore);
        if (iRider == 0) {
            int profile = cBELibrary_getProfileIndex(0);
            int character = cBELibrary_getCharacterID(0);
            cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
            if (reward->isMountainConquered(profile, character)) {
                if (reward->isAwardReceived(profile, profile, 0) == 0) // retail asks for character number `profile`
                    reward->awardUser(profile, character, 0);
            }
        }
        if (bAreResultsLocked && !PC_HOOK_HANDLED(career_coop_ranking, iRider)) // PC: co-op: both medals (pc/ctm)
            score->processRiderRanking(iRider, iRanking[iRider], riderScore);
    }
    PC_HOOK(track_finish, iRider, uiFinalScores[iRider]); // PC: an imported track's own records (pc/tracks/results.cpp)
}
#endif

//100%
INCLUDE_ASM("main/gamemode", riderCheckpointHit__12cGameModeManii);
#ifdef SKIP_ASM
/** @return whether the checkpoint gave the rider time */
bool cGameModeMan::riderCheckpointHit(int iRider, int iSecsAdded)
{
    return aHandler[iCurrModeHandler]->riderCheckpointHit(iRider, iSecsAdded);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", riderGateHit__12cGameModeManii);
#ifdef SKIP_ASM
void cGameModeMan::riderGateHit(int iRider, int iGateID)
{
    aHandler[iCurrModeHandler]->riderGateHit(iRider, iGateID);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", getHeatScore__12cGameModeManii);
#ifdef SKIP_ASM
unsigned int cGameModeMan::getHeatScore(int iRider, int iHeat)
{
    return aHandler[iCurrModeHandler]->getHeatScore(iRider, iHeat);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", writeToReplayFrame__12cGameModeManP14cBxReplayFrame);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/** The cheat characters, the path and iRestoreHeat are not saved: a replay does without them. */
void cGameModeMan::writeToReplayFrame(cBxReplayFrame* data)
{
    data->write((const char*)&iCurrModeHandler, 4);
    data->write((const char*)&iHeatNum, 4);
    data->write((const char*)&iCurrentGameEvent, 4);
    data->write((const char*)&iNumberAI, 4);
    data->write((const char*)&iSimAI, 4);
    data->write((const char*)iCharacters, sizeof(iCharacters));
    data->write((const char*)&iLocation, 4);
    data->write((const char*)&iNextLocation, 4);
    data->write((const char*)&iNextHeat, 4);
    data->write((const char*)iRanking, sizeof(iRanking));
    data->write((const char*)iCharRank, sizeof(iCharRank));
    data->write((const char*)&uiTimeLimit, 4);
    data->write((const char*)&uiPointTarget, 4);
    data->write((const char*)&unk_80, 4);
    data->write((const char*)uiFinalScores, sizeof(uiFinalScores));
    data->write((const char*)&bIsEventDone, 4);
    data->write((const char*)&bIsTimedEvent, 4);
    data->write((const char*)&bHasPointTarget, 4);
    data->write((const char*)&unk_90, 4);
    data->write((const char*)&unk_94, 4);
    data->write((const char*)&bIsLastHeat, 4);
    data->write((const char*)&bAreResultsLocked, 4);
    aHandler[iCurrModeHandler]->writeToReplayFrame(static_cast<cReplayFramePtr*>(data));
}
#endif
//100%
INCLUDE_ASM("main/gamemode", readFromReplayFrame__12cGameModeManP14cBxReplayFrame);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cGameModeMan::readFromReplayFrame(cBxReplayFrame* data)
{
    data->read((char*)&iCurrModeHandler, 4);
    data->read((char*)&iHeatNum, 4);
    data->read((char*)&iCurrentGameEvent, 4);
    data->read((char*)&iNumberAI, 4);
    data->read((char*)&iSimAI, 4);
    data->read((char*)iCharacters, sizeof(iCharacters));
    data->read((char*)&iLocation, 4);
    data->read((char*)&iNextLocation, 4);
    data->read((char*)&iNextHeat, 4);
    data->read((char*)iRanking, sizeof(iRanking));
    data->read((char*)iCharRank, sizeof(iCharRank));
    data->read((char*)&uiTimeLimit, 4);
    data->read((char*)&uiPointTarget, 4);
    data->read((char*)&unk_80, 4);
    data->read((char*)uiFinalScores, sizeof(uiFinalScores));
    data->read((char*)&bIsEventDone, 4);
    data->read((char*)&bIsTimedEvent, 4);
    data->read((char*)&bHasPointTarget, 4);
    data->read((char*)&unk_90, 4);
    data->read((char*)&unk_94, 4);
    data->read((char*)&bIsLastHeat, 4);
    data->read((char*)&bAreResultsLocked, 4);
    aHandler[iCurrModeHandler]->readFromReplayFrame(static_cast<cReplayFramePtr*>(data));
}
#endif

//100%
INCLUDE_ASM("main/gamemode", sortScores__12cGameModeMani);
#ifdef SKIP_ASM
/** Ranks the riders by uiFinalScores, the highest first: who is in each place, and which place each rider has. */
void cGameModeMan::sortScores(int NumberOfRiders)
{
    for (int i = 0; i < kMaxRiders; i++) {
        iRanking[i] = i;
        iCharRank[i] = i;
    }
    qsort(iCharRank, NumberOfRiders, sizeof(iCharRank[0]), cmpScores);
    qsort(iRanking, NumberOfRiders, sizeof(iRanking[0]), cmpRanks);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", sortTimes__12cGameModeMani);
#ifdef SKIP_ASM
/** The same with times: the lowest first. */
void cGameModeMan::sortTimes(int NumberOfRiders)
{
    for (int i = 0; i < kMaxRiders; i++) {
        iRanking[i] = i;
        iCharRank[i] = i;
    }
    qsort(iCharRank, NumberOfRiders, sizeof(iCharRank[0]), cmpTimes);
    qsort(iRanking, NumberOfRiders, sizeof(iRanking[0]), cmpRanks);
}
#endif
