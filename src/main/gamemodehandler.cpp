#include "common.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "ai/player.h"
#include "be/beintreward.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "replay/frameptr.h"
#include "pc_hook.h"
#include "be/be.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "libc.h"
#include "main/memcard.h"
#include "main/updaterate.h"

#ifdef SKIP_ASM
const int kDidNotFinishTime = 100 * 60 * kFrameUpdateHz; // the time of those who never finish
const int kMedalPlaces = 3;                              // these also ride in the final
const float kFirstPlaceBoost = 0.7f;                     // a start with this much boost, of a full bar
const float kSecondPlaceBoost = 0.35f;

static inline bool hasFinished(cRider* rider)
{
    return rider->mFinishTime >= 0.0f;
}

static inline bool isNoCourse(int locationID)
{
    return locationID >= kLOCATION_HUB_A;
}

static inline bool isStation(int locationID)
{
    return isNoCourse(locationID) && locationID < kLOCATION_DEBUG;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", purge__16cGameModeHandler);
#ifdef SKIP_ASM
/** Leaves the manager with no event. */
void cGameModeHandler::purge()
{
    pManager->bIsEventDone = true;
    pManager->iCurrModeHandler = -1;
    pManager->iLocation = -1;
    pManager->iNextLocation = -1;
    pManager->iCurrentGameEvent = -1;
    pManager->bIsLastHeat = false;
    pManager->iHeatNum = 0;
    pManager->iNextHeat = 0;
    pManager->iRestoreHeat = 0;
    pManager->iNumberAI = 0;
    pManager->iSimAI = 0;
    pManager->uiTimeLimit = 0;
    pManager->uiPointTarget = 0;
    pManager->unk_80 = 0;
    pManager->bIsTimedEvent = false;
    pManager->bHasPointTarget = false;
    pManager->unk_90 = 0;
    pManager->unk_94 = 0;
    memset(pManager->iCharacters, 0, sizeof(pManager->iCharacters));
    memset(pManager->iCheatCharacters, 0, sizeof(pManager->iCheatCharacters));
    cleanRiderRanksTime();
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", cleanRiderRanksPoints__16cGameModeHandler);
#ifdef SKIP_ASM
/** Before a scored event: no points yet. (The nines go into every byte: a rank is 0x09090909 until it is known.) */
void cGameModeHandler::cleanRiderRanksPoints()
{
    memset(cGameModeMan::iRanking, 9, sizeof(cGameModeMan::iRanking));
    memset(cGameModeMan::iCharRank, 0, sizeof(cGameModeMan::iCharRank));
    memset(cGameModeMan::uiFinalScores, 0, sizeof(cGameModeMan::uiFinalScores));
    memset(cGameModeMan::bDidNotFinish, 0, sizeof(cGameModeMan::bDidNotFinish));
    memset(cGameModeMan::bGiveUp, 0, sizeof(cGameModeMan::bGiveUp));
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", cleanRiderRanksTime__16cGameModeHandler);
#ifdef SKIP_ASM
/** Before a timed event: every time is 0x09090909 ticks, later than any that is ridden. */
void cGameModeHandler::cleanRiderRanksTime()
{
    memset(cGameModeMan::iRanking, 9, sizeof(cGameModeMan::iRanking));
    memset(cGameModeMan::iCharRank, 0, sizeof(cGameModeMan::iCharRank));
    memset(cGameModeMan::uiFinalScores, 9, sizeof(cGameModeMan::uiFinalScores));
    memset(cGameModeMan::bDidNotFinish, 0, sizeof(cGameModeMan::bDidNotFinish));
    memset(cGameModeMan::bGiveUp, 0, sizeof(cGameModeMan::bGiveUp));
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__16cGMBigAirHandler);
#ifdef SKIP_ASM
/**
 * The heats are ranked by different sums: the first alone, the second with the first, the final alone. Only the player
 * (and one other in a single Slopestyle) really rides; the others get their scores for all heats before the first.
 */
void cGMBigAirHandler::init()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int i;
    int gamePath = cBENewRaceInterface_newRace.cGamePath;
    pManager->bHasPointTarget = false;
    pManager->uiPointTarget = 0;
    if (gamePath != kGAMEPATH_WORLDCIRCUIT) { // a single event is a final
        pManager->iNumberAI = 5;
        if (pManager->iCurrentGameEvent == kGAMEEVENT_SLOPESTYLE)
            pManager->iSimAI = 4;
        else
            pManager->iSimAI = 5;
        pManager->iNextLocation = -1;
        pManager->unk_90 = 0;
        if (pManager->iCurrentGameEvent == kGAMEEVENT_SLOPESTYLE)
            pManager->unk_94 = 1;
        else
            pManager->unk_94 = 0;
        memset(uiScore, 0, sizeof(uiScore));
        cleanRiderRanksPoints();
        if (pManager->bIsEventDone == true)
            buildRaceCharacterLineup();
        pManager->iNextHeat = cGameModeMan::kFinalHeat;
        pManager->iRestoreHeat = cGameModeMan::kFinalHeat;
        fillScoreTable();
    }
    pManager->uiTimeLimit = race->getTimeLimit(pManager->iHeatNum) * kFrameUpdateHz;
    if (pManager->iCurrentGameEvent == kGAMEEVENT_SUPERPIPE)
        pManager->unk_94 = 0;
    else
        pManager->unk_94 = 1;
    pManager->iHeatNum = pManager->iNextHeat;
    switch (pManager->iHeatNum) {
    case 0:
    case cGameModeMan::kHeat1:
        pManager->iHeatNum = cGameModeMan::kHeat1;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        pManager->iRestoreHeat = cGameModeMan::kHeat1;
        pManager->iNumberAI = 5;
        pManager->bIsTimedEvent = true;
        pManager->unk_90 = 0;
        pManager->bAreResultsLocked = false;
        pManager->bIsLastHeat = false;
        pManager->unk_80 = 0;
        pManager->iSimAI = 5;
        pManager->iNextLocation = -1;
        uiScore[0][0] = 0;
        uiScore[1][0] = 0;
        uiScore[2][0] = 0;
        if (pManager->bIsEventDone == true) {
            memset(uiScore, 0, sizeof(uiScore));
            cleanRiderRanksPoints();
            buildRaceCharacterLineup();
            fillScoreTable();
        }
        // The two who will be best in the final are loaded for the podium.
        cGameModeMan::uiFinalScores[0] = 0;
        for (i = 1; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[2][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        SSXApp->Game->AI->PodiumActorList[0] = pManager->iCharacters[cGameModeMan::iCharRank[0]];
        SSXApp->Game->AI->PodiumActorList[1] = pManager->iCharacters[cGameModeMan::iCharRank[1]];
        for (i = 1; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[0][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        pManager->bIsEventDone = false;
        break;
    case cGameModeMan::kHeat2:
        pManager->bAreResultsLocked = false;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        pManager->iRestoreHeat = cGameModeMan::kHeat1;
        pManager->bIsLastHeat = false;
        cGameModeMan::uiFinalScores[0] = 0;
        for (i = 1; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[1][i] + uiScore[0][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        break;
    case cGameModeMan::kFinalHeat:
        pManager->bIsLastHeat = true;
        pManager->iNextHeat = cGameModeMan::kFinalHeat;
        pManager->iRestoreHeat = cGameModeMan::kFinalHeat;
        pManager->bIsTimedEvent = true;
        pManager->bAreResultsLocked = false;
        pManager->bIsEventDone = false;
        cGameModeMan::uiFinalScores[0] = 0;
        for (i = 1; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[2][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        break;
    }
    PC_HOOK(freestyle_rules, pManager); // PC: solo Freestyle, its clock (pc/tracks/freestyle.cpp)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__16cGMBigAirHandleri);
#ifdef SKIP_ASM
/**
 * The first three go to the final, after the first heat or after the two together; the others ride the second heat or
 * have lost. A medal place in the final wins the event. A win gives the player a head start of boost.
 */
void cGMBigAirHandler::raceFinish(int iRider)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int gamePath = cBENewRaceInterface_newRace.cGamePath;
    int humanRider = player->getHumanRider(false);
    tRiderStats stats = SSXApp->Game->AI->getRider(iRider)->mMetrix->Totals;
    if (SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
        uiScore[pManager->iHeatNum - 1][iRider] = 0;
        cGameModeMan::bDidNotFinish[iRider] = true;
    } else {
        uiScore[pManager->iHeatNum - 1][iRider] = stats.TotalPoints;
        cGameModeMan::bDidNotFinish[iRider] = false;
    }
    if (!SSXApp->Game->AI->isRaceFinished())
        return;

    switch (pManager->iHeatNum) {
    case cGameModeMan::kHeat1:
        pManager->iRestoreHeat = pManager->iNextHeat;
        for (int i = 0; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[0][i] + uiScore[1][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        if (cGameModeMan::iRanking[iRider] < kMedalPlaces)
            pManager->iNextHeat = cGameModeMan::kFinalHeat;
        else
            pManager->iNextHeat = pManager->iHeatNum + 1;
        for (int i = 0; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[0][i];
        if (cGameModeMan::iRanking[iRider] >= kMedalPlaces) {
            pManager->sortScores(pManager->iNumberAI + 1);
            if (cGameModeMan::iRanking[iRider] >= kMedalPlaces) {
                SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
                break;
            }
        }
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
        break;
    case cGameModeMan::kHeat2:
        for (int i = 0; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[0][i] + uiScore[1][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        for (int i = 0; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[1][i];
        pManager->iRestoreHeat = pManager->iNextHeat;
        if (cGameModeMan::iRanking[iRider] < kMedalPlaces) {
            pManager->iNextHeat = cGameModeMan::kFinalHeat;
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
            if (gamePath == kGAMEPATH_WORLDCIRCUIT && cGameModeMan::iRanking[iRider] == cGameModeMan::kFirstPlace)
                player->recordDifficultyWin(0);
        } else {
            pManager->iNextHeat = cGameModeMan::kHeat1;
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
            if (gamePath == kGAMEPATH_WORLDCIRCUIT)
                player->recordDifficultyLoss(0);
        }
        break;
    case cGameModeMan::kFinalHeat: {
        pManager->bAreResultsLocked = true;
        int last = SSXApp->Game->AI->getNumComputers();
        for (int i = 0; i < last + 1; i++) {
            cRider* rider = SSXApp->Game->AI->getRider(i);
            if (!hasFinished(rider))
                uiScore[2][i] = rider->estimateFinishScore();
        }
        for (int i = 0; i < pManager->iNumberAI + 1; i++)
            cGameModeMan::uiFinalScores[i] = uiScore[2][i];
        pManager->sortScores(pManager->iNumberAI + 1);
        cGameModeMan* gm = pManager;
        gm->iRestoreHeat = gm->iNextHeat;
        bool lost = cGameModeMan::iRanking[iRider] >= kMedalPlaces;
        if (gamePath == kGAMEPATH_WORLDCIRCUIT && !lost) {
            gm->iNextHeat = 0;
            gm->iRestoreHeat = 0;
        } else {
            gm->iNextHeat = cGameModeMan::kFinalHeat;
        }
        if (lost) {
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
            if (gamePath == kGAMEPATH_WORLDCIRCUIT)
                player->recordDifficultyLoss(0);
        } else {
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
            if (gamePath == kGAMEPATH_WORLDCIRCUIT)
                player->recordDifficultyWin(0);
        }
        break;
    }
    }
    int place = cGameModeMan::iRanking[humanRider];
    if (place == cGameModeMan::kFirstPlace)
        SSXApp->Game->AI->getPlayer(0)->BoostPowerBar = kFirstPlaceBoost;
    else if (place == cGameModeMan::kSecondPlace)
        SSXApp->Game->AI->getPlayer(0)->BoostPowerBar = kSecondPlaceBoost;
    else
        SSXApp->Game->AI->getPlayer(0)->BoostPowerBar = 0.0f;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", riderCheckpointHit__16cGMBigAirHandlerii);
#ifdef SKIP_ASM
/** Slopestyle's checkpoints give time. @return false when the time was up before this one was reached. */
bool cGMBigAirHandler::riderCheckpointHit(int iRider, int iSecsAdded)
{
    if (pManager->iCurrentGameEvent == kGAMEEVENT_SLOPESTYLE) {
        unsigned int now = SSXApp->Game->AI->getAITick();
        pManager->uiTimeLimit = pManager->uiTimeLimit + iSecsAdded * kFrameUpdateHz;
        if (pManager->uiTimeLimit < now)
            return false;
        return true;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", buildRaceCharacterLineup);
#ifdef SKIP_ASM
/** Who rides a scored event: the player, the rival (in the career) and the other characters in any order. */
void cGMBigAirHandler::buildRaceCharacterLineup()
{
    int numOthers = 0;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int humanRider = player->getHumanRider(false);
    int playerChar = player->getRiderCharID(humanRider);
    int rivalChar = race->getRival();
    int others[cGameModeMan::kMaxRiders];

    for (int i = 0; i < cGameModeMan::kMaxRiders; i++) {
        if (i != playerChar && i != rivalChar) {
            others[numOthers] = i;
            numOthers++;
        }
    }
    shuffleIntArray(others, numOthers);
    pManager->iCharacters[0] = playerChar;
    pManager->iCheatCharacters[0] = player->getRiderCheatCharID(humanRider);
    pManager->iCharacters[1] = rivalChar;
    pManager->iCheatCharacters[1] = 0;
    for (int i = 0; i < numOthers && i + 2 < cGameModeMan::kMaxRiders; i++) {
        pManager->iCharacters[i + 2] = others[i];
        pManager->iCheatCharacters[i + 2] = 0;
    }
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_WORLDCIRCUIT)
        pManager->iCharacters[1] = others[numOthers - 1];
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", fillScoreTable__16cGMBigAirHandler);
#ifdef SKIP_ASM
/** Rolls the scores of the riders who only take part on paper, all heats at once (a single event has one for all). */
void cGMBigAirHandler::fillScoreTable()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int numSimulated = pManager->iSimAI;
    int numRiding = pManager->iNumberAI - numSimulated;
    int rider = 0;
    for (int i = 0; i < numRiding + 1; i++) {
        cGameModeMan::iRanking[i] = 5 - i;
        for (int heat = 0; heat < 3; heat++)
            uiScore[heat][i] = 0;
        cGameModeMan::uiFinalScores[i] = uiScore[0][i];
        rider++;
    }
    int firstSimulated = numRiding + 1;
    for (int i = 0; i < numSimulated; i++) {
        for (int heat = 0; heat < 3; heat++) {
            int gamePath = cBENewRaceInterface_newRace.cGamePath;
            bool oneForAll = gamePath != kGAMEPATH_WORLDCIRCUIT && heat != 0;
            if (oneForAll)
                uiScore[heat][rider] = uiScore[0][rider];
            else
                uiScore[heat][rider] = race->getSimThreshold(heat + 1, i, player->getDifficultyLevel(0));
        }
        cGameModeMan::uiFinalScores[rider] = uiScore[0][rider];
        cGameModeMan::iRanking[rider] = i;
        rider++;
    }
    pManager->sortScores(firstSimulated + numSimulated);
    PC_HOOK(career_coop_podium, this); // PC: co-op Freestyle: the podium's scores doubled (pc/ctm)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", getHeatScore__16cGMBigAirHandlerii);
#ifdef SKIP_ASM
unsigned int cGMBigAirHandler::getHeatScore(int iRider, int iHeat)
{
    if (pManager->iHeatNum < iHeat)
        return 0;
    return uiScore[iHeat][iRider];
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", writeToReplayFrame__16cGMBigAirHandlerP15cReplayFramePtr);
#ifdef SKIP_ASM
/** Retail bug: 160 bytes are 40 more than the table has. */
void cGMBigAirHandler::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)uiScore, 160);
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", readFromReplayFrame__16cGMBigAirHandlerP15cReplayFramePtr);
#ifdef SKIP_ASM
/** Retail bug: overwrites the 40 bytes after the object. */
void cGMBigAirHandler::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)uiScore, 160);
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__17cGMMPSlopeHandler);
#ifdef SKIP_ASM
/** Two players, one heat, no others. */
void cGMMPSlopeHandler::init()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->unk_94 = 0;
    pManager->unk_90 = 0;
    pManager->bAreResultsLocked = false;
    pManager->iNumberAI = 0;
    pManager->iSimAI = 0;
    pManager->bIsLastHeat = true;
    pManager->iLocation = -1;
    pManager->iNextLocation = -1;
    pManager->iHeatNum = cGameModeMan::kFinalHeat;
    pManager->iNextHeat = cGameModeMan::kFinalHeat;
    pManager->iRestoreHeat = cGameModeMan::kFinalHeat;
    pManager->bIsTimedEvent = true;
    pManager->uiTimeLimit = race->getTimeLimit(cGameModeMan::kFinalHeat) * kFrameUpdateHz;
    pManager->uiPointTarget = 0;
    pManager->bHasPointTarget = false;
    memset(pManager->iCharacters, -1, sizeof(pManager->iCharacters));
    cleanRiderRanksPoints();
    pManager->iCharacters[0] = player->getPlayerCharID(0);
    pManager->iCharacters[1] = player->getPlayerCharID(1);
    pManager->iCheatCharacters[0] = player->getPlayerCheatCharID(0);
    pManager->iCheatCharacters[1] = player->getPlayerCheatCharID(1);
    LastCheckpointHit[0] = 0;
    LastCheckpointHit[1] = 0;
    PC_HOOK(freestyle_multi, pManager); // PC: a Track Packs event in Multi Play, its clock (pc/tracks)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__17cGMMPSlopeHandleri);
#ifdef SKIP_ASM
void cGMMPSlopeHandler::raceFinish(int iRider)
{
    cAI* ai = SSXApp->Game->AI;
    tRiderStats stats = ai->getRider(iRider)->mMetrix->Totals;
    bool didNotFinish = SSXApp->Game->AI->getRider(iRider)->mDidNotFinish != 0;
    if (PC_HOOK_HANDLED(net_trick_finish, iRider, &stats.TotalPoints, didNotFinish)) // PC: online Showoff, a rider on
        didNotFinish = false;                                                        // AUTO (pc/net/format.cpp)
    if (didNotFinish) {
        cGameModeMan::uiFinalScores[iRider] = 0;
        cGameModeMan::bDidNotFinish[iRider] = true;
    } else {
        cGameModeMan::uiFinalScores[iRider] = stats.TotalPoints;
        cGameModeMan::bDidNotFinish[iRider] = false;
    }
    if (ai->isRaceFinished()) {
        pManager->bIsEventDone = true;
        pManager->bAreResultsLocked = true;
        pManager->sortScores(2);
        PC_HOOK(net_trick_ranked, iRider); // PC: online Showoff, the places follow its result (pc/net/format.cpp)
        if (cGameModeMan::iRanking[iRider] > 0)
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", riderCheckpointHit__17cGMMPSlopeHandlerii);
#ifdef SKIP_ASM
/** Only the first of the two at a checkpoint brings time, for both. @return whether this rider was the first */
bool cGMMPSlopeHandler::riderCheckpointHit(int iRider, int iSecsAdded)
{
    if (PC_HOOK_HANDLED(net_checkpoint, iRider, &iSecsAdded)) // PC: online Jam's own clocks; 3-6 riders' counts (L2)
        return iSecsAdded != 0;                               // (pc/net/format.cpp: iSecsAdded is its verdict)
    LastCheckpointHit[iRider]++;
    int other = 0;
    if (iRider == 0)
        other = 1;
    if (LastCheckpointHit[other] >= LastCheckpointHit[iRider])
        return false;
    if (pManager->iCurrentGameEvent == kGAMEEVENT_SLOPESTYLE) {
        if (pManager->uiTimeLimit < (unsigned int)SSXApp->Game->AI->getAITick())
            return false;
        pManager->uiTimeLimit = iSecsAdded * kFrameUpdateHz + pManager->uiTimeLimit;
        return true;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__14cGMRaceHandler);
#ifdef SKIP_ASM
// The characters of the best three but the player, for the next heat.
static inline void lineUpQualified(int* pLineup, int humanRider)
{
    for (int i = 0; i < 3; i++) {
        int rider = cGameModeMan::iCharRank[i];
        if (rider != humanRider) {
            int cheatChar = cGameModeHandler::pManager->iCheatCharacters[rider];
            if (cheatChar == 0)
                *pLineup = cGameModeHandler::pManager->iCharacters[rider];
            else
                *pLineup = cheatChar;
            pLineup++;
        }
    }
}

/**
 * Starts a heat. Its riders are picked once: a heat that is ridden again keeps them. A single event is a final with
 * the first heat's riders.
 */
void cGMRaceHandler::init()
{
    if (PC_HOOK_HANDLED(career_coop_heat, this)) // PC: an online co-op career Race: 2v2v2's line-ups (pc/ctm)
        return;
    pManager->bAreResultsLocked = false;
    pManager->iHeatNum = pManager->iNextHeat;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int gamePath = cBENewRaceInterface_newRace.cGamePath;
    if (gamePath != kGAMEPATH_WORLDCIRCUIT && pManager->iHeatNum != cGameModeMan::kFinalHeat) {
        pManager->iHeatNum = cGameModeMan::kFinalHeat;
        mHeat3Ready = false;
    }
    int heat = pManager->iHeatNum;
    pManager->uiPointTarget = 0;
    pManager->bHasPointTarget = false;
    switch (heat) {
    case 0:
    case cGameModeMan::kHeat1:
        pManager->bIsLastHeat = false;
        pManager->iHeatNum = cGameModeMan::kHeat1;
        pManager->iSimAI = 0;
        pManager->iNumberAI = 5;
        if (pManager->bIsEventDone == true) {
            buildHeatLineups();
            applyHeatLineup();
        }
        memset(uiTime, 9, sizeof(uiTime));
        cleanRiderRanksTime();
        pManager->iNextLocation = -1;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        pManager->iRestoreHeat = cGameModeMan::kHeat1;
        pManager->uiTimeLimit = 0;
        pManager->unk_80 = 0;
        pManager->bIsEventDone = false;
        pManager->bIsTimedEvent = false;
        pManager->unk_90 = 1;
        pManager->unk_94 = 0;
        mHeat2Ready = false;
        mHeat3Ready = false;
        break;
    case cGameModeMan::kHeat2:
        pManager->bIsLastHeat = false;
        pManager->iNumberAI = 5;
        pManager->iSimAI = 0;
        if (!mHeat2Ready) {
            int humanRider = player->getHumanRider(false);
            mLineup[1][0] = player->getRiderCharID(humanRider);
            lineUpQualified(&mLineup[1][1], humanRider);
            applyHeatLineup();
        }
        pManager->iNextLocation = -1;
        pManager->iNextHeat = cGameModeMan::kHeat2;
        pManager->iRestoreHeat = cGameModeMan::kHeat2;
        memset(cGameModeMan::uiFinalScores, 9, sizeof(cGameModeMan::uiFinalScores));
        memset(cGameModeMan::iRanking, 0, sizeof(cGameModeMan::iRanking));
        memset(uiTime[1], 9, sizeof(uiTime[1]));
        pManager->uiTimeLimit = 0;
        pManager->unk_80 = 0;
        pManager->bIsEventDone = false;
        pManager->bIsTimedEvent = false;
        pManager->unk_90 = 0;
        pManager->unk_94 = 0;
        mHeat2Ready = true;
        mHeat3Ready = false;
        break;
    case cGameModeMan::kFinalHeat:
        pManager->iNumberAI = 5;
        pManager->iSimAI = 0;
        pManager->bIsLastHeat = true;
        if (!mHeat3Ready) {
            if (gamePath != kGAMEPATH_WORLDCIRCUIT) {
                buildHeatLineups();
                pManager->iHeatNum = cGameModeMan::kHeat1;
                applyHeatLineup();
                pManager->iHeatNum = heat;
                memset(uiTime, 9, sizeof(uiTime));
                cleanRiderRanksTime();
            } else {
                int humanRider = player->getHumanRider(false);
                mLineup[2][0] = player->getRiderCharID(humanRider);
                mLineup[2][1] = race->getRival();
                lineUpQualified(&mLineup[2][2], humanRider);
                applyHeatLineup();
            }
        }
        pManager->iNextLocation = -1;
        pManager->iNextHeat = cGameModeMan::kFinalHeat;
        pManager->iRestoreHeat = cGameModeMan::kFinalHeat;
        memset(cGameModeMan::uiFinalScores, 9, sizeof(cGameModeMan::uiFinalScores));
        memset(cGameModeMan::iRanking, 9, sizeof(cGameModeMan::iRanking));
        memset(uiTime[2], 9, sizeof(uiTime[2]));
        pManager->uiTimeLimit = 0;
        pManager->unk_80 = 0;
        pManager->bIsEventDone = false;
        pManager->bIsTimedEvent = false;
        pManager->unk_90 = 0;
        pManager->unk_94 = 0;
        mHeat3Ready = true;
        mHeat2Ready = false;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", buildHeatLineups__14cGMRaceHandler);
#ifdef SKIP_ASM
/**
 * Deals ten characters over the three heats: the eight others and two of the seven cheat characters 10 to 16. The
 * places of those who qualify, and the rival's in the final, stay open until then.
 */
void cGMRaceHandler::buildHeatLineups()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int playerChar = player->getRiderCharID(player->getHumanRider(false));
    int rivalChar = race->getRival();
    int others[10];
    others[0] = GMrand() % 7 + 10;
    others[1] = GMrand() % 6 + 10;
    if (others[1] >= others[0])
        others[1]++; // not the same one twice
    int numOthers = 0;
    for (int i = 0; i < 10; i++) {
        if (i != playerChar && i != rivalChar) {
            others[numOthers + 2] = i;
            numOthers++;
        }
        if (numOthers + 2 >= 10)
            break;
    }
    shuffleIntArray(others, 10);
    mLineup[0][0] = playerChar;
    mLineup[0][1] = others[0];
    mLineup[0][2] = others[1];
    mLineup[0][3] = others[2];
    mLineup[0][4] = others[3];
    mLineup[0][5] = others[4];
    mLineup[1][3] = others[5];
    mLineup[1][4] = others[6];
    mLineup[1][5] = others[7];
    mLineup[2][4] = others[8];
    mLineup[2][5] = others[9];
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", applyHeatLineup__14cGMRaceHandler);
#ifdef SKIP_ASM
/** Hands the heat's riders to the manager. A cheat character rides on the player's own character's files. */
void cGMRaceHandler::applyHeatLineup()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int humanRider = player->getHumanRider(false);
    int playerChar = player->getRiderCharID(humanRider);
    int playerCheatChar = player->getRiderCheatCharID(humanRider);
    int heat = pManager->iHeatNum - 1;
    if (heat < 0)
        heat = 0;
    for (int i = 0; i < 6; i++) {
        int character = mLineup[heat][i];
        if (character >= 10) {
            pManager->iCheatCharacters[i] = character;
            character = playerChar;
        } else {
            pManager->iCheatCharacters[i] = 0;
        }
        pManager->iCharacters[i] = character;
        if (i == humanRider)
            pManager->iCheatCharacters[i] = playerCheatChar;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__14cGMRaceHandleri);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * The first three of a heat go on to the next; others ride it again. The difficulty follows how clear the result was:
 * a lead of 10, 5 or 3 seconds counts as a win, and what counts as a loss gets milder with each heat.
 */
void cGMRaceHandler::raceFinish(int iRider)
{
    if (PC_HOOK_HANDLED(career_coop_finish, this, iRider)) // PC: an online co-op career Race: 2v2v2's heats (pc/ctm)
        return;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBE::getBE()->getInterface(kInt_Newrace);
    int humanRider = player->getHumanRider(false);
    int heat = pManager->iHeatNum - 1;
    cAI* ai = SSXApp->Game->AI;
    if (!ai->isRaceFinished() || !SSXApp->Game->AI->getRider(iRider)->isComputer()) {
        int finishTick = ai->getRider(iRider)->mFinishTick;
        if (SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
            uiTime[heat][iRider] = kDidNotFinishTime;
            cGameModeMan::bDidNotFinish[iRider] = true;
        } else {
            uiTime[heat][iRider] = finishTick;
            cGameModeMan::bDidNotFinish[iRider] = false;
        }
    }
    if (!ai->isRaceFinished())
        return;
    if (!SSXApp->Game->AI->getRider(iRider)->isHuman())
        return;

    for (int i = 0; i < pManager->iNumberAI + 1; i++) {
        if (!hasFinished(ai->getRider(i)))
            uiTime[heat][i] = ai->getRider(i)->estimateFinishTick();
        cGameModeMan::uiFinalScores[i] = uiTime[heat][i];
    }
    pManager->sortTimes(cGameModeMan::kMaxRiders);
    pManager->iRestoreHeat = pManager->iNextHeat;
    if (cGameModeMan::iRanking[humanRider] < kMedalPlaces) {
        pManager->iNextHeat = pManager->iHeatNum + 1;
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
        if (pManager->iHeatNum == cGameModeMan::kFinalHeat) {
            pManager->bIsEventDone = true;
            pManager->iNextHeat = cGameModeMan::kFinalHeat;
        }
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT) {
            if (cGameModeMan::iRanking[humanRider] == cGameModeMan::kFirstPlace) {
                if ((pManager->iHeatNum < cGameModeMan::kHeat2
                     && cGameModeMan::uiFinalScores[1] - cGameModeMan::uiFinalScores[0] > 10 * kFrameUpdateHz)
                    || (pManager->iHeatNum == cGameModeMan::kHeat2
                        && cGameModeMan::uiFinalScores[1] - cGameModeMan::uiFinalScores[0] > 5 * kFrameUpdateHz)
                    || (pManager->iHeatNum == cGameModeMan::kFinalHeat
                        && cGameModeMan::uiFinalScores[1] - cGameModeMan::uiFinalScores[0] > 3 * kFrameUpdateHz))
                    player->recordDifficultyWin(1);
            }
            if (pManager->iHeatNum == cGameModeMan::kFinalHeat) {
                pManager->iNextHeat = 0;
                pManager->iRestoreHeat = 0;
            }
        }
    } else {
        pManager->iNextHeat = pManager->iHeatNum;
        mHeat2Ready = true;
        mHeat3Ready = true;
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT) {
            if (pManager->iHeatNum < cGameModeMan::kHeat2
                || (pManager->iHeatNum == cGameModeMan::kHeat2 && cGameModeMan::iRanking[humanRider] >= 4)
                || (pManager->iHeatNum == cGameModeMan::kFinalHeat
                    && cGameModeMan::iRanking[humanRider] == cGameModeMan::kLastPlace))
                player->recordDifficultyLoss(1);
        }
    }
    if (pManager->iHeatNum == cGameModeMan::kFinalHeat)
        pManager->bAreResultsLocked = true;
    int place = cGameModeMan::iRanking[humanRider];
    if (place == cGameModeMan::kFirstPlace)
        SSXApp->Game->AI->getPlayer(0)->BoostPowerBar = kFirstPlaceBoost;
    else if (place == cGameModeMan::kSecondPlace)
        SSXApp->Game->AI->getPlayer(0)->BoostPowerBar = kSecondPlaceBoost;
    else
        SSXApp->Game->AI->getPlayer(0)->BoostPowerBar = 0.0f;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", riderGateHit__14cGMRaceHandlerii);
#ifdef SKIP_ASM
void cGMRaceHandler::riderGateHit(int, int)
{
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", writeToReplayFrame__14cGMRaceHandlerP15cReplayFramePtr);
#ifdef SKIP_ASM
/** The whole object, its vtable pointer included. */
void cGMRaceHandler::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)this, sizeof(cGMRaceHandler));
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", readFromReplayFrame__14cGMRaceHandlerP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGMRaceHandler::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)this, sizeof(cGMRaceHandler));
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__16cGMMPRaceHandler);
#ifdef SKIP_ASM
/** Two players against four others or, online, as many as they agreed on. */
void cGMMPRaceHandler::init()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    pManager->iCurrentGamePath = kGAMEPATH_MULTIPLAYER;
    pManager->unk_94 = 0;
    pManager->unk_90 = 0;
    pManager->bAreResultsLocked = false;
    pManager->bIsLastHeat = true;
    pManager->bIsTimedEvent = false;
    pManager->iCurrentGameEvent = kGAMEEVENT_RACE;
    pManager->iHeatNum = cGameModeMan::kFinalHeat;
    pManager->iNextHeat = cGameModeMan::kFinalHeat;
    pManager->iRestoreHeat = cGameModeMan::kFinalHeat;
    pManager->iNextLocation = -1;
    pManager->iNumberAI = 4;
    SSXApp->BE->getInterface(kInt_Network);
    // PC: a descriptor race takes the network game's AI count too (pc/net/race.cpp: online N humans + 6 - N AI)
    if (cBENetworkInterface_networkOpt.bIsNetworkGame || PC_HOOK_HANDLED(race_mp_rules, pManager)) {
        cBE::getBE()->getInterface(kInt_Newrace);
        pManager->iNumberAI = cBENewRaceInterface_newRace.iNumberAI;
    }
    pManager->iSimAI = 0;
    pManager->unk_80 = 0;
    pManager->uiTimeLimit = 0;
    pManager->uiPointTarget = 0;
    pManager->bHasPointTarget = false;
    memset(uiTime, 9, sizeof(uiTime));
    cleanRiderRanksTime();
    pManager->iCharacters[0] = player->getPlayerCharID(0);
    pManager->iCharacters[1] = player->getPlayerCharID(1);
    pManager->iCheatCharacters[0] = player->getPlayerCheatCharID(0);
    pManager->iCheatCharacters[1] = player->getPlayerCheatCharID(1);
    if (pManager->bIsEventDone == true)
        buildLineup();
    PC_HOOK(race_lineup, pManager); // PC: online, every rider a different character (pc/net)
    pManager->bIsEventDone = false;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__16cGMMPRaceHandleri);
#ifdef SKIP_ASM
// The riders of a multiplayer race: its AI and its two humans. The host's descriptor races seat 1-6 humans (online N2:
// N humans + 6 - N AI), cAI::NumberOfPlayersAllocated of them; an offline split-screen race has 2 there too.
static inline int MPRaceRiders(cAI* ai)
{
#ifdef HOST
    return cGameModeHandler::pManager->iNumberAI + ai->NumberOfPlayersAllocated;
#else
    return cGameModeHandler::pManager->iNumberAI + 2;
#endif /* HOST */
}

void cGMMPRaceHandler::raceFinish(int iRider)
{
    cAI* ai = SSXApp->Game->AI;
    if (!ai->isRaceFinished() || !ai->getRider(iRider)->isComputer()) {
        if (SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
            cGameModeMan::uiFinalScores[iRider] = uiTime[iRider] = kDidNotFinishTime;
            cGameModeMan::bDidNotFinish[iRider] = true;
        } else {
            cGameModeMan::uiFinalScores[iRider] = uiTime[iRider] = ai->getRider(iRider)->mFinishTick;
            cGameModeMan::bDidNotFinish[iRider] = false;
        }
    }
    if (ai->isRaceFinished()) {
        for (int i = 0; i < MPRaceRiders(ai); i++) {
            if (!hasFinished(ai->getRider(i)) && i != iRider)
                uiTime[i] = ai->getRider(i)->estimateFinishTick();
            cGameModeMan::uiFinalScores[i] = uiTime[i];
        }
        pManager->sortTimes(cGameModeMan::kMaxRiders);
        if (cGameModeMan::iRanking[iRider] >= kMedalPlaces)
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
        pManager->bAreResultsLocked = true;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", writeToReplayFrame__16cGMMPRaceHandlerP15cReplayFramePtr);
#ifdef SKIP_ASM
/** The whole object, its vtable pointer included. */
void cGMMPRaceHandler::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)this, sizeof(cGMMPRaceHandler));
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", readFromReplayFrame__16cGMMPRaceHandlerP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGMMPRaceHandler::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)this, sizeof(cGMMPRaceHandler));
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", func_0023B0A8);
#ifdef SKIP_ASM
/** The other riders: the characters the two players did not take, in any order. */
void cGMMPRaceHandler::buildLineup()
{
    int characters[cGameModeMan::kMaxRiders];
    int i;
    for (i = 0; i < cGameModeMan::kMaxRiders; i++)
        characters[i] = i;
    shuffleIntArray(characters, cGameModeMan::kMaxRiders);
    int slot = 2;
    for (i = 0; i < cGameModeMan::kMaxRiders; i++) {
        if (characters[i] != pManager->iCharacters[0] && characters[i] != pManager->iCharacters[1]) {
            int character = characters[i];
            if (slot >= cGameModeMan::kMaxRiders)
                break;
            pManager->iCharacters[slot] = character;
            pManager->iCheatCharacters[slot] = 0;
            slot++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__18cGMFreerideHandler);
#ifdef SKIP_ASM
/** The player alone, with no end. */
void cGMFreerideHandler::init()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    pManager->iHeatNum = cGameModeMan::kHeat1;
    pManager->bIsLastHeat = true;
    pManager->iNumberAI = 0;
    pManager->iSimAI = 0;
    memset(pManager->iCharacters, -1, sizeof(pManager->iCharacters));
    pManager->iCharacters[player->getHumanRider(false)] = player->getRiderCharID(player->getHumanRider(false));
    cleanRiderRanksPoints();
    pManager->iNextHeat = cGameModeMan::kHeat1;
    pManager->iRestoreHeat = cGameModeMan::kHeat1;
    pManager->bAreResultsLocked = true;
    pManager->uiTimeLimit = 0;
    pManager->uiPointTarget = 0;
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->bIsTimedEvent = false;
    pManager->bHasPointTarget = false;
    pManager->unk_90 = 0;
    pManager->unk_94 = 0;
    pManager->iNextLocation = -1;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__14cGMTimeHandler);
#ifdef SKIP_ASM
/** A peak's time challenge. The time to beat gets shorter with the medal the player already has. */
void cGMTimeHandler::init()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    pManager->iHeatNum = cGameModeMan::kHeat1;
    int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
    pManager->iNumberAI = 0;
    pManager->iCurrentGameEvent = gameEvent;
    pManager->iSimAI = 0;
    pManager->bHasPointTarget = false;
    switch (gameEvent) {
    case kGAMEEVENT_TIME_PEAK1:
        pManager->iNextLocation = kLOCATION_ARA1;
        pManager->iLocation = kLOCATION_ABC1;
        break;
    case kGAMEEVENT_TIME_PEAK2:
        pManager->iLocation = kLOCATION_DBC2;
        pManager->iNextLocation = kLOCATION_DRA4;
        break;
    case kGAMEEVENT_TIME_PEAK3:
        pManager->iLocation = kLOCATION_EBC3;
        pManager->iNextLocation = kLOCATION_ERA5;
        break;
    }
    int medal = score->getBestMedalOnTrack(0, pManager->iLocation, pManager->iCurrentGameEvent);
    mCurrentDifficulty = 0;
    if (medal == kMEDAL_GOLD || medal == kMEDAL_SILVER) // a platinum one counts as none, unlike in cGMPointHandler
        mCurrentDifficulty = 2;
    else if (medal == kMEDAL_BRONZE)
        mCurrentDifficulty = 1;
    uiTimeToBeat = race->getPeakGoal(pManager->iCurrentGameEvent, mCurrentDifficulty) * kFrameUpdateHz;
    pManager->bIsTimedEvent = true;
    pManager->uiTimeLimit = uiTimeToBeat;
    pManager->uiPointTarget = uiTimeToBeat;
    pManager->iNextHeat = cGameModeMan::kHeat2;
    pManager->iRestoreHeat = cGameModeMan::kHeat2;
    cleanRiderRanksTime();
    memset(pManager->iCharacters, -1, sizeof(pManager->iCharacters));
    pManager->iCharacters[player->getHumanRider(false)] = player->getRiderCharID(player->getHumanRider(false));
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->unk_90 = 0;
    pManager->unk_94 = 0;
    pManager->bIsLastHeat = false;
    pManager->bAreResultsLocked = false;
    uiTrackProgress = 0;
    PC_HOOK(marathon_lineup, pManager); // PC: a Marathon run: every rider's character (pc/net)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__14cGMTimeHandleri);
#ifdef SKIP_ASM
/** In time, the medal goes by the times of the three difficulties; too late, the player starts again. */
void cGMTimeHandler::raceFinish(int iRider)
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cGameModeMan::uiFinalScores[iRider] = SSXApp->Game->AI->getRider(iRider)->mFinishTick;
    pManager->bAreResultsLocked = true;
    if (SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
        cGameModeMan::uiFinalScores[iRider] = kDidNotFinishTime;
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        cGameModeMan::bDidNotFinish[iRider] = true;
    } else if (uiTimeToBeat < cGameModeMan::uiFinalScores[iRider]) {
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        cGameModeMan::bDidNotFinish[iRider] = false;
    } else {
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
        pManager->bIsEventDone = true;
        unsigned int hardTime = race->getPeakGoal(pManager->iCurrentGameEvent, 2) * kFrameUpdateHz;
        unsigned int mediumTime = race->getPeakGoal(pManager->iCurrentGameEvent, 1) * kFrameUpdateHz;
        if (hardTime >= cGameModeMan::uiFinalScores[iRider])
            cGameModeMan::iRanking[iRider] = 0;
        else if (mediumTime >= cGameModeMan::uiFinalScores[iRider])
            cGameModeMan::iRanking[iRider] = 1;
        else
            cGameModeMan::iRanking[iRider] = 2;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", riderCheckpointHit__14cGMTimeHandlerii);
#ifdef SKIP_ASM
/** Shows how far ahead of the time to beat the player is at each station of the peak. */
bool cGMTimeHandler::riderCheckpointHit(int, int)
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (isStation(race->getLocationID())) {
        int splitTime = race->getPeakSplitTimePoints(cBENewRaceInterface_newRace.cGameEvent, mCurrentDifficulty,
                                                     uiTrackProgress);
        cAI* ai = SSXApp->Game->AI;
        int raceTime = ai->getRaceTimeElapsed();
        if (splitTime != 0)
            ai->getRider(0)->mMetrix->evSplitTime(raceTime - splitTime);
        uiTrackProgress++;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__19cGMRivalTimeHandler);
#ifdef SKIP_ASM
/** A duel: the player and the rival or, with friends, the two players. */
void cGMRivalTimeHandler::init()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    pManager->iHeatNum = cGameModeMan::kHeat1;
    pManager->iNumberAI = 1;
    pManager->iSimAI = 0;
    pManager->iLocation = -1;
    pManager->iNextHeat = cGameModeMan::kHeat1;
    pManager->iRestoreHeat = cGameModeMan::kHeat1;
    pManager->uiTimeLimit = 0;
    pManager->uiPointTarget = 0;
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->bIsTimedEvent = false;
    pManager->bHasPointTarget = false;
    pManager->unk_90 = 0;
    pManager->unk_94 = 0;
    pManager->iNextLocation = -1;
    pManager->bIsLastHeat = true;
    pManager->bAreResultsLocked = false;
    cleanRiderRanksTime();
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        pManager->iNumberAI = 0;
        int firstHuman = player->getHumanRider(false);
        int secondHuman = player->getHumanRider(true);
        pManager->iCharacters[firstHuman] = player->getRiderCharID(firstHuman);
        pManager->iCheatCharacters[firstHuman] = player->getRiderCheatCharID(firstHuman);
        pManager->iCharacters[secondHuman] = player->getRiderCharID(secondHuman);
        pManager->iCheatCharacters[secondHuman] = player->getRiderCheatCharID(secondHuman);
    } else {
        memset(pManager->iCharacters, -1, sizeof(pManager->iCharacters));
        pManager->iCharacters[player->getHumanRider(false)] = player->getRiderCharID(player->getHumanRider(false));
        pManager->iCharacters[player->getHumanRider(false) + 1] = race->getRival();
        pManager->iCheatCharacters[player->getHumanRider(false) + 1] = 0;
    }
    PC_HOOK(career_coop_rivals, pManager); // PC: co-op: the rival pair, a duel (pc/ctm)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__19cGMRivalTimeHandleri);
#ifdef SKIP_ASM
void cGMRivalTimeHandler::raceFinish(int iRider)
{
    if (!SSXApp->Game->AI->isRaceFinished() || !SSXApp->Game->AI->getRider(iRider)->isComputer()) {
        cRider* rider = SSXApp->Game->AI->getRider(iRider);
        if (rider->mDidNotFinish) {
            cGameModeMan::uiFinalScores[iRider] = kDidNotFinishTime;
            cGameModeMan::bDidNotFinish[iRider] = true;
        } else {
            cGameModeMan::uiFinalScores[iRider] = rider->mFinishTick;
            cGameModeMan::bDidNotFinish[iRider] = false;
        }
    }
    if (!SSXApp->Game->AI->isRaceFinished())
        return;
    if (!SSXApp->Game->AI->getRider(iRider)->isHuman())
        return;

    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        pManager->sortTimes(cGameModeMan::kMaxRiders);
        pManager->bAreResultsLocked = true;
        int winner = 1;
        if (cGameModeMan::uiFinalScores[0] < cGameModeMan::uiFinalScores[1])
            winner = 0;
        if (iRider == winner)
            return;
    } else {
        for (int i = 0; i < pManager->iNumberAI + 1; i++) {
            cRider* rider = SSXApp->Game->AI->getRider(i);
            if (!hasFinished(rider))
                cGameModeMan::uiFinalScores[i] = rider->estimateFinishTick();
        }
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int humanRider = player->getHumanRider(false);
        pManager->bAreResultsLocked = true;
        pManager->sortTimes(cGameModeMan::kMaxRiders);
        if (cGameModeMan::iRanking[humanRider] == cGameModeMan::kFirstPlace
            && !SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
            pManager->bIsEventDone = true;
            pManager->iRestoreHeat = pManager->iNextHeat;
            pManager->iNextHeat = 0;
            return;
        }
    }
    SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__20cGMRivalPointHandler);
#ifdef SKIP_ASM
/** The same duel for points, against the clock. */
void cGMRivalPointHandler::init()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    pManager->iLocation = -1;
    pManager->iRestoreHeat = cGameModeMan::kHeat1;
    pManager->iHeatNum = cGameModeMan::kHeat1;
    pManager->iNumberAI = 1;
    pManager->iSimAI = 0;
    pManager->iNextHeat = cGameModeMan::kHeat1;
    pManager->iNextLocation = -1;
    pManager->uiTimeLimit = race->getTimeLimit(cGameModeMan::kHeat1) * kFrameUpdateHz;
    pManager->bAreResultsLocked = false;
    pManager->uiPointTarget = 0;
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->bIsTimedEvent = true;
    pManager->bHasPointTarget = false;
    pManager->unk_90 = 0;
    pManager->unk_94 = 0;
    pManager->bIsLastHeat = true;
    cleanRiderRanksPoints();
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        pManager->iNumberAI = 0;
        int firstHuman = player->getHumanRider(false);
        int secondHuman = player->getHumanRider(true);
        pManager->iCharacters[firstHuman] = player->getRiderCharID(firstHuman);
        pManager->iCheatCharacters[firstHuman] = player->getRiderCheatCharID(firstHuman);
        pManager->iCharacters[secondHuman] = player->getRiderCharID(secondHuman);
        pManager->iCheatCharacters[secondHuman] = player->getRiderCheatCharID(secondHuman);
    } else {
        memset(pManager->iCharacters, -1, sizeof(pManager->iCharacters));
        pManager->iCharacters[player->getHumanRider(false)] = player->getRiderCharID(player->getHumanRider(false));
        pManager->iCharacters[player->getHumanRider(false) + 1] = race->getRival();
        pManager->iCheatCharacters[player->getHumanRider(false) + 1] = 0;
    }
    PC_HOOK(freestyle_jam, pManager); // PC: Untracked's Freestyle, the jam's time limit (pc/tracks)
    PC_HOOK(career_coop_rivals, pManager); // PC: co-op: the rival pair, a duel (pc/ctm)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__20cGMRivalPointHandleri);
#ifdef SKIP_ASM
void cGMRivalPointHandler::raceFinish(int iRider)
{
    cRider* rider = SSXApp->Game->AI->getRider(iRider);
    if (rider->mDidNotFinish) {
        cGameModeMan::uiFinalScores[iRider] = 0;
        cGameModeMan::bDidNotFinish[iRider] = true;
    } else {
        tRiderStats stats = rider->mMetrix->Totals;
        cGameModeMan::bDidNotFinish[iRider] = false;
        cGameModeMan::uiFinalScores[iRider] = stats.TotalPoints;
    }
    if (!SSXApp->Game->AI->isRaceFinished())
        return;

    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        pManager->sortScores(2);
        pManager->bAreResultsLocked = true;
        int winner = 1;
        if (cGameModeMan::uiFinalScores[0] > cGameModeMan::uiFinalScores[1])
            winner = 0;
        if (iRider == winner)
            return;
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
    } else {
        for (int i = 0; i < pManager->iNumberAI + 1; i++) {
            cRider* rider = SSXApp->Game->AI->getRider(i);
            if (!hasFinished(rider))
                cGameModeMan::uiFinalScores[i] = rider->estimateFinishScore();
        }
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int humanRider = player->getHumanRider(false);
        pManager->bAreResultsLocked = true;
        pManager->sortScores(2);
        if (cGameModeMan::iRanking[humanRider] == cGameModeMan::kFirstPlace
            && !SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
            SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
            pManager->bIsEventDone = true;
            pManager->iRestoreHeat = pManager->iNextHeat;
            pManager->iNextHeat = 0;
            return;
        }
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__15cGMPointHandler);
#ifdef SKIP_ASM
/** A peak's points challenge: the same three difficulties, in hundreds of points, and against the clock. */
void cGMPointHandler::init()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    pManager->iHeatNum = cGameModeMan::kHeat1;
    int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
    pManager->iNumberAI = 0;
    pManager->iCurrentGameEvent = gameEvent;
    pManager->iSimAI = 0;
    switch (gameEvent) {
    case kGAMEEVENT_POINTS_PEAK1:
        pManager->iLocation = kLOCATION_ABC1;
        pManager->iNextLocation = kLOCATION_ASS1;
        break;
    case kGAMEEVENT_POINTS_PEAK2:
        pManager->iLocation = kLOCATION_DBC2;
        pManager->iNextLocation = kLOCATION_DSS2;
        break;
    case kGAMEEVENT_POINTS_PEAK3:
        pManager->iLocation = kLOCATION_EBC3;
        pManager->iNextLocation = kLOCATION_ERA5;
        break;
    }
    unsigned int medal = score->getBestMedalOnTrack(0, pManager->iLocation, pManager->iCurrentGameEvent);
    mCurrentDifficulty = 0;
    if (medal < kMEDAL_BRONZE)
        mCurrentDifficulty = 2;
    else if (medal == kMEDAL_BRONZE)
        mCurrentDifficulty = 1;
    uiScoreToBeat = race->getPeakGoal(pManager->iCurrentGameEvent, mCurrentDifficulty) * 100;
    pManager->uiPointTarget = uiScoreToBeat;
    pManager->uiTimeLimit = race->getPeakTimeLimit(pManager->iCurrentGameEvent, mCurrentDifficulty) * kFrameUpdateHz;
    pManager->iNextHeat = cGameModeMan::kHeat2;
    pManager->iRestoreHeat = cGameModeMan::kHeat2;
    cleanRiderRanksPoints();
    memset(pManager->iCharacters, -1, sizeof(pManager->iCharacters));
    pManager->iCharacters[player->getHumanRider(false)] = player->getRiderCharID(player->getHumanRider(false));
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->bIsTimedEvent = true;
    pManager->bHasPointTarget = true;
    pManager->unk_90 = 0;
    pManager->unk_94 = 0;
    pManager->bIsLastHeat = false;
    pManager->bAreResultsLocked = false;
    uiTrackProgress = 0;
    PC_HOOK(marathon_lineup, pManager); // PC: a Marathon run: every rider's character (pc/net)
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", raceFinish__15cGMPointHandleri);
#ifdef SKIP_ASM
void cGMPointHandler::raceFinish(int iRider)
{
    tRiderStats stats = SSXApp->Game->AI->getRider(iRider)->mMetrix->Totals;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (SSXApp->Game->AI->getRider(iRider)->mDidNotFinish) {
        cGameModeMan::uiFinalScores[iRider] = 0;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
        cGameModeMan::bDidNotFinish[iRider] = true;
    } else if (stats.TotalPoints < (int)pManager->uiPointTarget) {
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = false;
        cGameModeMan::uiFinalScores[iRider] = stats.TotalPoints;
        pManager->iNextHeat = cGameModeMan::kHeat1;
        cGameModeMan::bDidNotFinish[iRider] = false;
    } else {
        int hardScore = race->getPeakGoal(pManager->iCurrentGameEvent, 2) * 100;
        int mediumScore = race->getPeakGoal(pManager->iCurrentGameEvent, 1) * 100;
        SSXApp->Game->AI->getRider(iRider)->ShouldCelebrateAtFinish = true;
        cGameModeMan::uiFinalScores[iRider] = stats.TotalPoints;
        pManager->bIsEventDone = true;
        if (stats.TotalPoints >= hardScore)
            cGameModeMan::iRanking[iRider] = 0;
        else if (stats.TotalPoints >= mediumScore)
            cGameModeMan::iRanking[iRider] = 1;
        else
            cGameModeMan::iRanking[iRider] = 2;
    }
    pManager->bAreResultsLocked = true;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", riderCheckpointHit__15cGMPointHandlerii);
#ifdef SKIP_ASM
/** As cGMTimeHandler's, in points. */
bool cGMPointHandler::riderCheckpointHit(int, int)
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (isStation(race->getLocationID())) {
        int splitPoints = race->getPeakSplitTimePoints(cBENewRaceInterface_newRace.cGameEvent, mCurrentDifficulty,
                                                       uiTrackProgress) * 100;
        cRiderMetrix* metrix = SSXApp->Game->AI->getRider(0)->mMetrix;
        int points = metrix->Totals.TotalPoints;
        if (splitPoints != 0)
            metrix->evSplitPoints(points - splitPoints);
        uiTrackProgress++;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", init__15cGMDebugHandler);
#ifdef SKIP_ASM
/** One heat with as many others as the menu asked for. Nothing in retail creates this handler. */
void cGMDebugHandler::init()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    pManager->iHeatNum = cGameModeMan::kHeat1;
    pManager->bIsLastHeat = true;
    pManager->iNumberAI = cBENewRaceInterface_newRace.iNumberAI;
    pManager->iSimAI = 0;
    int humanRider = player->getHumanRider(false);
    int playerChar = player->getRiderCharID(humanRider);
    int characters[cGameModeMan::kMaxRiders];
    for (int i = 0; i < cGameModeMan::kMaxRiders; i++)
        characters[i] = i;
    shuffleIntArray(characters, cGameModeMan::kMaxRiders);
    int next = 0;
    for (int i = 0; i < cGameModeMan::kMaxRiders; i++) {
        if (i != humanRider) {
            int character = characters[next];
            if (character == playerChar) {
                next++;
                character = characters[next];
            }
            pManager->iCharacters[i] = character;
            next++;
        } else {
            pManager->iCharacters[i] = playerChar;
        }
    }
    cleanRiderRanksPoints();
    pManager->iNextHeat = cGameModeMan::kHeat1;
    pManager->uiTimeLimit = 0;
    pManager->uiPointTarget = 0;
    pManager->unk_80 = 0;
    pManager->bIsEventDone = false;
    pManager->bIsTimedEvent = false;
    pManager->bHasPointTarget = false;
    pManager->unk_90 = 0;
    pManager->iNextLocation = -1;
    pManager->iRestoreHeat = cGameModeMan::kHeat1;
    pManager->unk_94 = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamemodehandler", shuffleIntArray);
#ifdef SKIP_ASM
/** Mixes a list of characters by swapping two at random, 25 times. */
extern "C" void shuffleIntArray(int* values, unsigned int count)
{
    for (int i = 0; i < 25; i++) {
        unsigned int first = GMrand() % count;
        unsigned int second = GMrand() % count;
        int value = values[first];
        values[first] = values[second];
        values[second] = value;
    }
}
#endif
