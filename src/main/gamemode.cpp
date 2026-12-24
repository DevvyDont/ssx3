#include "common.h"
#include "ui/uistate.h"
#include "camera/camera.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "main/gamestate.h"
#include "replay/frameptr.h"
#include "replay/replay.h"
#include "be/beintnewrace.h"
#include "main/gamemode.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "replay/bxreplayframe.h"
#include "ui/uiengine.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif
#include "pc_hook.h"
#include "be/be.h"
#include "be/beintreward.h"
#include "visualfx/cutscenetransitionman.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/gamemodehandler.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "libc.h"

//100%
INCLUDE_ASM("main/gamemode", GMsrand);
#ifdef SKIP_ASM
/**
 * Seeds the shared game random generator GMrandom (kept in step between networked players).
 *
 * @param seed  the seed
 */
extern "C" void GMsrand(uint seed)
{
    cBxPseudoRng_Seed(GMrandom, seed);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", GMrand);
#ifdef SKIP_ASM
/**
 * Returns the next number from the shared game random generator GMrandom (cBxPseudoRng_NextInt).
 *
 * @return the next pseudo-random number
 */
extern "C" uint GMrand(void)
{
    return cBxPseudoRng_NextInt(GMrandom);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_getGM);
#ifdef SKIP_ASM
/**
 * Returns the game-mode manager, creating it and its game-mode handlers on first use.
 *
 * The manager is "GameModeMan" (0xA0 bytes); the handlers ("GM Handler") fill table cGameModeMan::aHandler, all but
 * slot 3. Some creations are retried up to three times while the result is 0, and slots 5 and 6 are checked twice.
 * A new manager starts with no event (-1), heat 0 and handler 0.
 *
 * @return the manager (cGameModeMan_instance)
 */
int* cGameModeMan::getGM()
{
    if (cGameModeMan_instance == 0) {
        cGameModeMan_instance = (cGameModeMan*)((int*)cMemMan_alloc(160, "GameModeMan", 0, 0));
        memset(cGameModeMan::aHandler, 0, 40);
        if (cGameModeMan::aHandler[0] == 0) {
            cGameModeMan::aHandler[0] = new ("GM Handler", 0, 0) cGMBigAirHandler;
            if (cGameModeMan::aHandler[0] == 0) {
                cGameModeMan::aHandler[0] = new ("GM Handler", 0, 0) cGMBigAirHandler;
                if (cGameModeMan::aHandler[0] == 0) {
                    cGameModeMan::aHandler[0] = new ("GM Handler", 0, 0) cGMBigAirHandler;
                }
            }
        }
        if (cGameModeMan::aHandler[1] == 0) {
            cGameModeMan::aHandler[1] = new ("GM Handler", 0, 0) cGMRaceHandler;
        }
        if (cGameModeMan::aHandler[2] == 0) {
            cGameModeMan::aHandler[2] = new ("GM Handler", 0, 0) cGMFreerideHandler;
        }
        if (cGameModeMan::aHandler[5] == 0) {
            cGameModeMan::aHandler[5] = new ("GM Handler", 0, 0) cGMRivalTimeHandler;
        }
        if (cGameModeMan::aHandler[4] == 0) {
            cGameModeMan::aHandler[4] = new ("GM Handler", 0, 0) cGMTimeHandler;
            if (cGameModeMan::aHandler[4] == 0) {
                cGameModeMan::aHandler[4] = new ("GM Handler", 0, 0) cGMTimeHandler;
                if (cGameModeMan::aHandler[4] == 0) {
                    cGameModeMan::aHandler[4] = new ("GM Handler", 0, 0) cGMTimeHandler;
                }
            }
        }
        if (cGameModeMan::aHandler[6] == 0) {
            cGameModeMan::aHandler[6] = new ("GM Handler", 0, 0) cGMRivalPointHandler;
        }
        if (cGameModeMan::aHandler[7] == 0) {
            cGameModeMan::aHandler[7] = new ("GM Handler", 0, 0) cGMPointHandler;
            if (cGameModeMan::aHandler[7] == 0) {
                cGameModeMan::aHandler[7] = new ("GM Handler", 0, 0) cGMPointHandler;
                if (cGameModeMan::aHandler[7] == 0) {
                    cGameModeMan::aHandler[7] = new ("GM Handler", 0, 0) cGMPointHandler;
                }
            }
        }
        if (cGameModeMan::aHandler[8] == 0) {
            cGameModeMan::aHandler[8] = new ("GM Handler", 0, 0) cGMMPRaceHandler;
        }
        if (cGameModeMan::aHandler[9] == 0) {
            cGameModeMan::aHandler[9] = new ("GM Handler", 0, 0) cGMMPSlopeHandler;
            if (cGameModeMan::aHandler[9] == 0) {
                cGameModeMan::aHandler[9] = new ("GM Handler", 0, 0) cGMMPSlopeHandler;
                if (cGameModeMan::aHandler[9] == 0) {
                    cGameModeMan::aHandler[9] = new ("GM Handler", 0, 0) cGMMPSlopeHandler;
                }
            }
        }
        if (cGameModeMan::aHandler[5] == 0) {
            cGameModeMan::aHandler[5] = new ("GM Handler", 0, 0) cGMRivalTimeHandler;
        }
        if (cGameModeMan::aHandler[6] == 0) {
            cGameModeMan::aHandler[6] = new ("GM Handler", 0, 0) cGMRivalPointHandler;
        }
        cGameModeMan* gm = cGameModeMan_instance;
        cGameModeHandler_pManager = (cGameModeMan*)gm;
        gm->iCurrentGameEvent = -1;
        gm->iHeatNum = 0;
        gm->iCurrModeHandler = 0;
        gm->unk_80 = 0;
    }
    return (int*)cGameModeMan_instance;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_purgeGM);
#ifdef SKIP_ASM
/**
 * Destroys the game mode manager: deletes the ten mode handlers and the singleton.
 *
 * Deletes each handler in cGameModeMan::aHandler (On Tour aHandler), frees cGameModeMan_instance and sets it to null.
 */
void cGameModeMan::purgeGM()
{
    int i;
    for (i = 0; i < 10; i++) {
        delete cGameModeMan::aHandler[i];
    }
    if (cGameModeMan_instance != 0) {
        delete cGameModeMan_instance;
    }
    cGameModeMan_instance = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_initGameMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cGameModeMan_restartHeat(cGameModeMan* self);

/**
 * Switches the game-mode manager to a new event type and picks the matching mode handler.
 *
 * Purges the current handler (its slot 3, cGameModeHandler_purge), stores @p type in iCurrentGameEvent and the new race's
 * cGamePath in iCurrentGamePath. Multiplayer (kGAMEPATH_MULTIPLAYER): the freestyle events (kGAMEEVENT_SLOPESTYLE,
 * SUPERPIPE, BIGAIR) -> kHANDLER_MPSLOPE, the rival events -> kHANDLER_RIVALTIME / RIVALPOINT, others kHANDLER_MPRACE.
 * Offline: freestyle events -> kHANDLER_BIGAIR, kGAMEEVENT_RACE -> kHANDLER_RACE, FREERIDE -> kHANDLER_FREERIDE, the
 * TIME_PEAK events -> kHANDLER_TIME, the rival events as online, the POINTS_PEAK events -> kHANDLER_POINT; other types
 * keep the purged handler index. Then sets bIsEventDone and calls cGameModeMan_restartHeat().
 *
 * @param type  the BE game event (newRace.cGameEvent)
 */
void cGameModeMan::initGameMode(int type)
{
    cBE::getBE()->getInterface(0);
    cGameModeHandler* gm = cGameModeMan::aHandler[iCurrModeHandler];
    gm->purge();
    iCurrentGameEvent = type;
    int net = cBENewRaceInterface_newRace.cGamePath;
    iCurrentGamePath = net;
    if (net == kGAMEPATH_MULTIPLAYER) {
        switch (type) {
        case kGAMEEVENT_RACE: iCurrModeHandler = kHANDLER_MPRACE; break;
        case kGAMEEVENT_SLOPESTYLE: iCurrModeHandler = kHANDLER_MPSLOPE; break;
        case kGAMEEVENT_BIGAIR: iCurrModeHandler = kHANDLER_MPSLOPE; break;
        case kGAMEEVENT_SUPERPIPE: iCurrModeHandler = kHANDLER_MPSLOPE; break;
        case kGAMEEVENT_RIVALTIME: iCurrModeHandler = kHANDLER_RIVALTIME; break;
        case kGAMEEVENT_RIVALPOINTS: iCurrModeHandler = kHANDLER_RIVALPOINT; break;
        default: iCurrModeHandler = kHANDLER_MPRACE; break;
        }
    } else {
        switch (type) {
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
INCLUDE_ASM("main/gamemode", cGameModeMan_clearRanking);
#ifdef SKIP_ASM
extern int cGameModeMan_iRanking[];

/**
 * Sets entry @p i of the rank table cGameModeMan_iRanking to -1.
 *
 * @param i  the rider index
 */
void cGameModeMan::clearRanking(int i)
{
    cGameModeMan_iRanking[i] = -1;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_restartHeat);
#ifdef SKIP_ASM
/**
 * Restarts the current heat: calls the current handler's virtual slot 2 and clears the six riders'
 * cGameModeMan::bGiveUp values.
 */
void cGameModeMan::restartHeat()
{
    int i;
    cGameModeHandler* obj = cGameModeMan::aHandler[iCurrModeHandler];
    obj->init();
    for (i = 5; i >= 0; i--) {
        cGameModeMan::bGiveUp[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_restorePreviousHeat__FPv);
#ifdef SKIP_ASM
/**
 * Takes back the last heat decision: copies iRestoreHeat (+0x74) into iNextHeat (+0x70).
 *
 * The pause dialog's onWidgetEvent (cOVTemplate_Dialog_onWidgetEvent) calls it.
 *
 * @return the restored heat number
 */
int cGameModeMan::restorePreviousHeat()
{
    int restoreHeat = iRestoreHeat;
    iNextHeat = restoreHeat;
    return restoreHeat;
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_raceFinish);
#ifdef SKIP_ASM
extern "C" int* cBENewRaceInterface_getLocation(void* iface);
extern "C" void cBEScoreInterface_processEventRiderStats(void* self, int idx, int a2, unsigned int v);
extern "C" int cBERewardInterface_isMountainConquered(void* self, int a, int b);


/**
 * Handles a rider finishing the race: tells the current mode handler, then records the result in the back
 * end.
 *
 * The result (with the rider's time or score, cGameModeMan::uiFinalScores) is only recorded at locations below 17 and when the
 * replay state is not 1-9. For rider 0, a conquered mountain leads to cBERewardInterface_awardUser() when
 * cBERewardInterface_isAwardReceived returns 0 (probably: not yet awarded). Locked results also record the rider's place
 * (cGameModeMan_iRanking).
 *
 * @param idx  rider index (On Tour iRider)
 * @param pRiderStats   the rider's stats (On Tour pRiderStats), passed to the score interface
 */
void cGameModeMan::raceFinish(int idx, int pRiderStats)
{
    cGameModeHandler* obj = cGameModeMan::aHandler[iCurrModeHandler];
    if (!PC_HOOK_HANDLED(career_coop_event_finish, idx) // PC: co-op Freestyle, rivals, peak runs (pc/ctm)
        && !PC_HOOK_HANDLED(net_leaver_finish, idx)) // PC: online, only gone players' riders out (pc/net/leaver.cpp)
        obj->raceFinish(idx);
    PC_HOOK(net_event_finish, idx); // PC: online: the backcountry Jam's places; a Race's non-finishers last (pc/net)
    if (*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0)) < 17) {
        int n = *(int*)SSXApp->Game->Replay;
        int ok = n != 0 && n < 10;
        if (!ok) {
            cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
            unsigned int riderScore = uiFinalScores[idx];
            PC_HOOK(career_coop_score, idx, &riderScore); // PC: co-op Freestyle: each rider's own score (pc/ctm)
            cBEScoreInterface_processEventRiderStats(score, idx, pRiderStats, riderScore);
            if (idx == 0) {
                int prof = cBELibrary_getProfileIndex(0);
                int ch = cBELibrary_getCharacterID(0);
                cBERewardInterface* rewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(13);
                if (cBERewardInterface_isMountainConquered(rewardInt, prof, ch)) {
                    if (rewardInt->isAwardReceived(prof, prof, 0) == 0) {
                        rewardInt->awardUser(prof, ch, 0);
                    }
                }
            }
            if (bAreResultsLocked && !PC_HOOK_HANDLED(career_coop_ranking, idx)) { // PC: co-op: both medals (pc/ctm)
                score->processRiderRanking(idx, cGameModeMan_iRanking[idx], riderScore);
            }
        }
    }
    PC_HOOK(track_finish, idx, uiFinalScores[idx]); // PC: an imported track's own records (pc/tracks/results.cpp)
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_riderCheckpointHit);
#ifdef SKIP_ASM
/**
 * Tells the current game mode that a rider passed a checkpoint.
 *
 * Calls virtual slot 6 of the current handler (cGameModeMan::aHandler[+0x4]) with both arguments.
 *
 * @param iRider  the rider
 * @param iSecsAdded  the seconds the checkpoint adds
 * @return the handler's result; cRiderMetrix::evCheckpoint shows the time-bonus effect when it is true
 */
bool cGameModeMan::riderCheckpointHit(int iRider, int iSecsAdded)
{
    cGameModeHandler* obj = cGameModeMan::aHandler[iCurrModeHandler];
    return obj->riderCheckpointHit(iRider, iSecsAdded);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_riderGateHit);
#ifdef SKIP_ASM
/**
 * Tells the current game-mode handler that a rider passed a gate (its virtual slot 7).
 *
 * @param iRider  rider index (On Tour iRider)
 * @param iGateID  gate id (On Tour iGateID)
 */
void cGameModeMan::riderGateHit(int iRider, int iGateID)
{
    cGameModeHandler* obj = cGameModeMan::aHandler[iCurrModeHandler];
    obj->riderGateHit(iRider, iGateID);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_getHeatScore);
#ifdef SKIP_ASM
/**
 * Asks the current game-mode handler (aHandler[iCurrModeHandler], slot 9) for a rider's score in one heat.
 *
 * @param iRider  the rider index (On Tour iRider)
 * @param iHeat  the heat (On Tour iHeat)
 * @return the handler's score
 */
unsigned int cGameModeMan::getHeatScore(int iRider, int iHeat)
{
    cGameModeHandler* obj = cGameModeMan::aHandler[iCurrModeHandler];
    return obj->getHeatScore(iRider, iHeat);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_writeToReplayFrame);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int cGameModeMan_iCharRank[];

/**
 * Saves the game-mode manager to a replay frame, then lets the current handler save itself (writeToReplayFrame).
 *
 * Writes iCurrModeHandler, iHeatNum, iCurrentGameEvent, iNumberAI, iSimAI, iCharacters, iLocation, iNextLocation,
 * iNextHeat, the score tables cGameModeMan_iRanking and cGameModeMan_iCharRank, uiTimeLimit, uiPointTarget, unk_80, the table cGameModeMan::uiFinalScores,
 * then bIsEventDone through bAreResultsLocked. iCurrentGamePath, iCheatCharacters and iRestoreHeat are not saved.
 *
 * @param data  the replay frame written to (On Tour cReplayFramePtr* data)
 */
void cGameModeMan::writeToReplayFrame(cBxReplayFrame* data)
{
    data->write((const char*)&iCurrModeHandler, 4);
    data->write((const char*)this, 4);
    data->write((const char*)&iCurrentGameEvent, 4);
    data->write((const char*)&iNumberAI, 4);
    data->write((const char*)&iSimAI, 4);
    data->write((const char*)&iCharacters[0], 40);
    data->write((const char*)&iLocation, 4);
    data->write((const char*)&iNextLocation, 4);
    data->write((const char*)&iNextHeat, 4);
    data->write((const char*)cGameModeMan_iRanking, 40);
    data->write((const char*)cGameModeMan_iCharRank, 40);
    data->write((const char*)&uiTimeLimit, 4);
    data->write((const char*)&uiPointTarget, 4);
    data->write((const char*)&unk_80, 4);
    data->write((const char*)uiFinalScores, 40);
    data->write((const char*)&bIsEventDone, 4);
    data->write((const char*)&bIsTimedEvent, 4);
    data->write((const char*)&bHasPointTarget, 4);
    data->write((const char*)&unk_90, 4);
    data->write((const char*)&unk_94, 4);
    data->write((const char*)&bIsLastHeat, 4);
    data->write((const char*)&bAreResultsLocked, 4);
    cGameModeMan::aHandler[iCurrModeHandler]->writeToReplayFrame(static_cast<cReplayFramePtr*>(data));
}
#endif
//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_readFromReplayFrame);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Restores the game-mode manager from a replay frame in cGameModeMan_writeToReplayFrame's order, then the handler.
 *
 * The handler is aHandler[iCurrModeHandler] after iCurrModeHandler has been read back (readFromReplayFrame).
 *
 * @param data  the replay frame read from (On Tour cReplayFramePtr* data)
 */
void cGameModeMan::readFromReplayFrame(cBxReplayFrame* data)
{
    data->read((char*)&iCurrModeHandler, 4);
    data->read((char*)this, 4);
    data->read((char*)&iCurrentGameEvent, 4);
    data->read((char*)&iNumberAI, 4);
    data->read((char*)&iSimAI, 4);
    data->read((char*)&iCharacters[0], 40);
    data->read((char*)&iLocation, 4);
    data->read((char*)&iNextLocation, 4);
    data->read((char*)&iNextHeat, 4);
    data->read((char*)cGameModeMan_iRanking, 40);
    data->read((char*)cGameModeMan_iCharRank, 40);
    data->read((char*)&uiTimeLimit, 4);
    data->read((char*)&uiPointTarget, 4);
    data->read((char*)&unk_80, 4);
    data->read((char*)uiFinalScores, 40);
    data->read((char*)&bIsEventDone, 4);
    data->read((char*)&bIsTimedEvent, 4);
    data->read((char*)&bHasPointTarget, 4);
    data->read((char*)&unk_90, 4);
    data->read((char*)&unk_94, 4);
    data->read((char*)&bIsLastHeat, 4);
    data->read((char*)&bAreResultsLocked, 4);
    cGameModeMan::aHandler[iCurrModeHandler]->readFromReplayFrame(static_cast<cReplayFramePtr*>(data));
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_sortScores);
#ifdef SKIP_ASM
extern "C" int cGameModeMan_cmpScores(const void* a, const void* b);
extern "C" int cGameModeMan_cmpRanks(const void* a, const void* b);
void qsort_view(void* base, int n, int size, int (*cmp)(const void*, const void*)) __asm__("qsort");

/**
 * Ranks the first @p n riders by score, highest first, into the rank tables.
 *
 * Resets cGameModeMan_iRanking and cGameModeMan_iCharRank to 0..9, then sorts cGameModeMan_iCharRank with qsort (qsort) and cGameModeMan_cmpScores, and
 * cGameModeMan_iRanking with cGameModeMan_cmpRanks, both over the scores in cGameModeMan::uiFinalScores. The game-mode handlers call it after every heat.
 *
 * @param n  number of riders to rank
 */
void cGameModeMan::sortScores(int n)
{
    int i;
    for (i = 0; i < 10; i++) {
        cGameModeMan_iRanking[i] = i;
        cGameModeMan_iCharRank[i] = i;
    }
    qsort_view(cGameModeMan_iCharRank, n, 4, cGameModeMan_cmpScores);
    qsort_view(cGameModeMan_iRanking, n, 4, cGameModeMan_cmpRanks);
}
#endif

//100%
INCLUDE_ASM("main/gamemode", cGameModeMan_sortTimes);
#ifdef SKIP_ASM
extern "C" int cGameModeMan_cmpTimes(const void* a, const void* b);

/**
 * Ranks the first @p n riders by time, lowest first, into the rank tables.
 *
 * Same as cGameModeMan_sortScores except that cGameModeMan_iCharRank is sorted with cGameModeMan_cmpTimes (ascending), so the smallest values in
 * cGameModeMan::uiFinalScores come first.
 *
 * @param n  number of riders to rank
 */
void cGameModeMan::sortTimes(int n)
{
    int i;
    for (i = 0; i < 10; i++) {
        cGameModeMan_iRanking[i] = i;
        cGameModeMan_iCharRank[i] = i;
    }
    qsort_view(cGameModeMan_iCharRank, n, 4, cGameModeMan_cmpTimes);
    qsort_view(cGameModeMan_iRanking, n, 4, cGameModeMan_cmpRanks);
}
#endif
