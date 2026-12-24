#ifndef MAIN_GAMEMODE_H
#define MAIN_GAMEMODE_H

// cGameModeMan: the rules of the event that runs. Each kind of event has a handler (main/gamemodehandler.h); the
// manager picks the one, keeps what they all need (the heat, the other riders, the limits) and holds the results. One
// instance (SSXApp->GameModeMan). Its evidence: docs/classes/gamemode.md.

#include "layout.h"
#include "common.h"

class cGameModeHandler;
struct cBxReplayFrame;
struct tRiderStats;

struct cGameModeMan {
    // iHeatNum (names ours).
    enum { kHeat1 = 1, kHeat2 = 2, kFinalHeat = 3 };
    // aHandler's slots (names ours; 3 stays empty). Without friends, BIGAIR is every freestyle event's.
    enum eModeHandler {
        kHANDLER_BIGAIR = 0, kHANDLER_RACE = 1, kHANDLER_FREERIDE = 2, kHANDLER_TIME = 4, kHANDLER_RIVALTIME = 5,
        kHANDLER_RIVALPOINT = 6, kHANDLER_POINT = 7, kHANDLER_MPRACE = 8, kHANDLER_MPSLOPE = 9, kHANDLER_NUM = 10
    };
    // Places in iRanking, of a race's six (names ours).
    enum { kFirstPlace = 0, kSecondPlace = 1, kLastPlace = 5 };
    enum { kMaxRiders = 10 }; // the tables' size

    int iHeatNum;                              // 0x00  the current heat
    int iCurrModeHandler;                      // 0x04  aHandler's index
    int iCurrentGameEvent;                     // 0x08  eBEGameEvent, -1 for none
    int iCurrentGamePath;                      // 0x0C  eBEGamePath
    int iNumberAI;                             // 0x10  the riders beside the players ...
    int iSimAI;                                // 0x14  ... and how many of them only get a rolled result
    int iCharacters[10];                       // 0x18  every rider's character, -1 for none
    int iCheatCharacters[10];                  // 0x40  ... and the cheat character it looks like, 0 for none
    int iLocation;                             // 0x68  eBELocationID of a peak challenge, -1 for none
    int iNextLocation;                         // 0x6C  where the career goes on after it
    int iNextHeat;                             // 0x70  the heat restartHeat will start
    int iRestoreHeat;                          // 0x74  iNextHeat before the last finish changed it
    unsigned int uiTimeLimit;                  // 0x78  in ticks
    unsigned int uiPointTarget;                // 0x7C
    int unk_80;                                // 0x80
    int bIsEventDone;                          // 0x84
    int bIsTimedEvent;                         // 0x88
    int bHasPointTarget;                       // 0x8C
    int unk_90;                                // 0x90
    int unk_94;                                // 0x94
    int bIsLastHeat;                           // 0x98
    int bAreResultsLocked;                     // 0x9C  the results count: they go to the back end

    static cGameModeMan* getGM() __asm__("cGameModeMan_getGM");
    void purgeGM() __asm__("cGameModeMan_purgeGM");
    void initGameMode(int iBEGameEvent) __asm__("cGameModeMan_initGameMode");
    void restartHeat() __asm__("cGameModeMan_restartHeat");
    int restorePreviousHeat() __asm__("cGameModeMan_restorePreviousHeat__FPv");
    void raceFinish(int iRider, const tRiderStats* pRiderStats) __asm__("cGameModeMan_raceFinish");
    bool riderCheckpointHit(int iRider, int iSecsAdded) __asm__("cGameModeMan_riderCheckpointHit");
    void riderGateHit(int iRider, int iGateID) __asm__("cGameModeMan_riderGateHit");
    unsigned int getHeatScore(int iRider, int iHeat) __asm__("cGameModeMan_getHeatScore");
    void writeToReplayFrame(cBxReplayFrame* data) __asm__("cGameModeMan_writeToReplayFrame");
    void readFromReplayFrame(cBxReplayFrame* data) __asm__("cGameModeMan_readFromReplayFrame");
    void sortScores(int NumberOfRiders) __asm__("cGameModeMan_sortScores");
    void sortTimes(int NumberOfRiders) __asm__("cGameModeMan_sortTimes");
    void clearRanking(int iRider) __asm__("cGameModeMan_clearRanking");
    // qsort's comparisons of two riders.
    static int cmpScores(const void* a, const void* b) __asm__("cGameModeMan_cmpScores");
    static int cmpTimes(const void* a, const void* b) __asm__("cGameModeMan_cmpTimes");
    static int cmpRanks(const void* a, const void* b) __asm__("cGameModeMan_cmpRanks");

    static cGameModeMan* instance __asm__("cGameModeMan_instance");
    static cGameModeHandler* aHandler[kHANDLER_NUM] __asm__("cGameModeMan_aHandler");
    // The results, for each rider: the points or ticks, whether they gave up or ran out of time, the place (0 is the
    // first). iCharRank is the other way round: who is in each place.
    static unsigned int uiFinalScores[kMaxRiders] __asm__("cGameModeMan_uiFinalScores");
    static int bDidNotFinish[kMaxRiders] __asm__("cGameModeMan_bDidNotFinish");
    static int iRanking[kMaxRiders] __asm__("cGameModeMan_iRanking");
    static int iCharRank[kMaxRiders] __asm__("cGameModeMan_iCharRank");
    static int bGiveUp[6] __asm__("cGameModeMan_bGiveUp");
};

CHECK_OFFSET(cGameModeMan, iHeatNum, 0x00);
CHECK_OFFSET(cGameModeMan, iCurrModeHandler, 0x04);
CHECK_OFFSET(cGameModeMan, iCurrentGameEvent, 0x08);
CHECK_OFFSET(cGameModeMan, iCurrentGamePath, 0x0C);
CHECK_OFFSET(cGameModeMan, iNumberAI, 0x10);
CHECK_OFFSET(cGameModeMan, iSimAI, 0x14);
CHECK_OFFSET(cGameModeMan, iCharacters, 0x18);
CHECK_OFFSET(cGameModeMan, iCheatCharacters, 0x40);
CHECK_OFFSET(cGameModeMan, iLocation, 0x68);
CHECK_OFFSET(cGameModeMan, iNextLocation, 0x6C);
CHECK_OFFSET(cGameModeMan, iNextHeat, 0x70);
CHECK_OFFSET(cGameModeMan, iRestoreHeat, 0x74);
CHECK_OFFSET(cGameModeMan, uiTimeLimit, 0x78);
CHECK_OFFSET(cGameModeMan, uiPointTarget, 0x7C);
CHECK_OFFSET(cGameModeMan, unk_80, 0x80);
CHECK_OFFSET(cGameModeMan, bIsEventDone, 0x84);
CHECK_OFFSET(cGameModeMan, bIsTimedEvent, 0x88);
CHECK_OFFSET(cGameModeMan, bHasPointTarget, 0x8C);
CHECK_OFFSET(cGameModeMan, unk_90, 0x90);
CHECK_OFFSET(cGameModeMan, unk_94, 0x94);
CHECK_OFFSET(cGameModeMan, bIsLastHeat, 0x98);
CHECK_OFFSET(cGameModeMan, bAreResultsLocked, 0x9C);
CHECK_SIZE(cGameModeMan, 0xA0);

extern cGameModeMan* cGameModeHandler_pManager; // cGameModeHandler::pManager, for those who need no handler

extern uint GMrandom[];

// The random numbers of the game itself, the same on both machines online (the presentation has BXrand).
extern "C" void GMsrand(uint seed);
extern "C" uint GMrand();

#endif /* MAIN_GAMEMODE_H */
