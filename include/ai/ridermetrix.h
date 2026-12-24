#ifndef AI_RIDERMETRIX_H
#define AI_RIDERMETRIX_H

#include "bool32.h"
#include "bx/memory.h"
#include "layout.h"
#include "ai/hudfx.h"

class cRider;
struct cBxReplayFrame;

// Where the names and offsets come from: docs/classes/ridermetrix.md.

// The next step of a bonus for holding something long: the seconds (or centimetres) it takes and what it pays. A
// negative target ends a table.
struct tHoldBonusDB {
    float minTarget;                // 0x0
    float points;                   // 0x4
};

CHECK_OFFSET(tHoldBonusDB, minTarget, 0x0);
CHECK_OFFSET(tHoldBonusDB, points, 0x4);
CHECK_SIZE(tHoldBonusDB, 0x8);

// The grabs a trick's name knows: the plain ones, their tweaks, then the ubers (gStrTrickNameGrab's order). The first
// grab of each kind follows its LISTHEAD, an empty name. (Values: retail's lists are two grabs longer than On Tour's.)
enum eTrickNameGrab {
    kTN_GRAB_NULL = 0,
    kTN_GRAB_OVERFLOW = 1,          // "Combo Grab": more than the name has room for
    kTN_GRAB_LISTHEAD = 2,
    kTN_TWEAK_LISTHEAD = 18,
    kTN_UBER_LISTHEAD = 34,
    kTN_GRAB_Num = 85
};

enum eTrickNameHandplant {
    kTN_HANDPLANT_NULL = 0, kTN_HANDPLANT_BAL = 1, kTN_HANDPLANT_TRANS = 2, kTN_HANDPLANT_Num = 3
};

// The other parts of a trick's name, as their word tables have them (these names are ours).
enum eTrickNameRail {               // the first four are eRailslideMode's
    kTN_RAIL_NULL = 0, kTN_RAIL_5050 = 1, kTN_RAIL_SWITCH_5050 = 2, kTN_RAIL_FS = 3, kTN_RAIL_BS = 4, kTN_RAIL_BONK = 5
};
enum eTrickNameTakeoff {
    kTN_TAKEOFF_NULL = 0, kTN_TAKEOFF_SWITCH = 1, kTN_TAKEOFF_RAIL = 2, kTN_TAKEOFF_RAIL_SWITCH = 3,
    kTN_TAKEOFF_LATE = 4, kTN_TAKEOFF_NOSE_PRESS = 5, kTN_TAKEOFF_TAIL_PRESS = 6
};
enum eTrickNameOrient { kTN_ORIENT_NULL = 0, kTN_ORIENT_FS = 1, kTN_ORIENT_BS = 2 };
enum eTrickNameFlip {
    kTN_FLIP_NULL = 0, kTN_FLIP_FRONT = 1, kTN_FLIP_BACK = 2, kTN_FLIP_RODEO = 3, kTN_FLIP_MISTY = 4
};
enum eTrickNameSpecial { kTN_SPECIAL_NULL = 0, kTN_SPECIAL_UNKNOWN = 1 }; // "???", then 53 names of their own
enum eTrickNameLand {
    kTN_LAND_NULL = 0, kTN_LAND_AIR = 1, kTN_LAND_FAKIE = 2, kTN_LAND_RAIL = 3, kTN_LAND_NOSE_PRESS = 4,
    kTN_LAND_TAIL_PRESS = 5
};
enum eTrickNamePress {
    kTN_PRESS_NULL = 0, kTN_PRESS_NOSE = 1, kTN_PRESS_TAIL = 2, kTN_PRESS_NOSE_SLIDE = 3, kTN_PRESS_TAIL_SLIDE = 4,
    kTN_PRESS_NOSE_BUTTER = 5, kTN_PRESS_TAIL_BUTTER = 6, kTN_PRESS_NOSE_MUFFIN = 7, kTN_PRESS_TAIL_MUFFIN = 8,
    kTN_PRESS_NOSE_PRESSIDENT = 9, kTN_PRESS_TAIL_PRESSIDENT = 10, kTN_PRESS_NOSE_BUDDHA = 11,
    kTN_PRESS_TAIL_BUDDHA = 12, kTN_PRESS_BUTTER = 13, kTN_PRESS_LIKE_BUTTER = 14, kTN_PRESS_SWEET_BUTTER = 15
};

// A trick's name: which word of each table it has, 0 for none. gGenTrickName writes it out.
struct tTrickNameDef {
    unsigned int rail : 3;          // w0 bits 0-2, eTrickNameRail
    unsigned int railSpin : 4;      // w0 bits 3-6, half turns on the rail
    unsigned int takeoff : 3;       // w0 bits 7-9, eTrickNameTakeoff
    unsigned int orient : 2;        // w0 bits 10-11, eTrickNameOrient
    unsigned int spin : 4;          // w0 bits 12-15, half turns
    unsigned int reps : 3;          // w0 bits 16-18, how many flips
    unsigned int flip : 3;          // w0 bits 19-21, eTrickNameFlip
    unsigned int special : 6;       // w0 bits 22-27, a name for the spin and flip together
    unsigned int postSpin : 4;      // w0 bits 28-31, half turns beside the flips
    unsigned int uberGrind : 3;     // w1 bits 0-2
    unsigned int grab : 7;          // w1 bits 3-9, eTrickNameGrab
    unsigned int toLate : 1;        // w1 bit 10
    unsigned int lateGrab : 7;      // w1 bits 11-17, eTrickNameGrab
    unsigned int handplant : 2;     // w1 bits 18-19, eTrickNameHandplant
    unsigned int press : 4;         // w1 bits 20-23, eTrickNamePress
    unsigned int land : 3;          // w1 bits 24-26, eTrickNameLand
    unsigned int monster : 5;       // w1 bits 27-31, a monster trick: it stands alone
};

CHECK_SIZE(tTrickNameDef, 0x8);

// A monster trick: a combination with a name and a bonus of its own.
struct tMonsterTrick {
    int id;                         // 0x0 tTrickNameDef::monster
    int points;                     // 0x4
    unsigned char reqOrient;        // 0x8 what the trick's name must have
    unsigned char reqSpin;          // 0x9
    unsigned char reqReps;          // 0xA
    unsigned char reqFlip;          // 0xB
    unsigned char reqPostSpin;      // 0xC
    unsigned char reqGrab;          // 0xD
    unsigned char reqLateGrab;      // 0xE
};

const int kNumMonsterTricks = 24;

CHECK_OFFSET(tMonsterTrick, id, 0x0);
CHECK_OFFSET(tMonsterTrick, points, 0x4);
CHECK_OFFSET(tMonsterTrick, reqOrient, 0x8);
CHECK_OFFSET(tMonsterTrick, reqSpin, 0x9);
CHECK_OFFSET(tMonsterTrick, reqReps, 0xA);
CHECK_OFFSET(tMonsterTrick, reqFlip, 0xB);
CHECK_OFFSET(tMonsterTrick, reqPostSpin, 0xC);
CHECK_OFFSET(tMonsterTrick, reqGrab, 0xD);
CHECK_OFFSET(tMonsterTrick, reqLateGrab, 0xE);
CHECK_SIZE(tMonsterTrick, 0x10);

// A rider's totals for the run.
struct tRiderStats {
    int SpinDegs;                   // 0x00
    int FlipDegs;                   // 0x04
    int NumGrabs;                   // 0x08
    int NumHandplants;              // 0x0C
    int NumRails;                   // 0x10
    int NumTricksLanded;            // 0x14
    int NumUberTricks;              // 0x18
    int NumSuperUberTricks;         // 0x1C
    int NumUberGrindTricks;         // 0x20
    int NumResets;                  // 0x24
    int NumWipeouts;                // 0x28
    int NumFrags;                   // 0x2C
    int NumDeaths;                  // 0x30
    int NumMultipliers;             // 0x34
    int NumComboChainLinks;         // 0x38
    int NumPerfectLandingBonus;     // 0x3C
    int NumLastSecondLandingBonus;  // 0x40
    float AirTime;                  // 0x44
    float GrabTime;                 // 0x48
    float RailDist;                 // 0x4C
    float BiggestAirTime;           // 0x50
    float BiggestGrabTime;          // 0x54
    float BiggestRailDist;          // 0x58
    float BiggestHandplantTime;     // 0x5C
    float MaxSpeedCPS;              // 0x60
    float MaxAvgSpeedCPS;           // 0x64
    float SumSpeedCPS;              // 0x68
    float SumTick;                  // 0x6C
    int TricksAtLevel[6];           // 0x70
    int LongestCombo;               // 0x88
    int BestComboPoints;            // 0x8C
    int BestTrickPoints;            // 0x90
    tTrickNameDef BestTrick;        // 0x94
    int TotalPoints;                // 0x9C
    int TotalStylePoints;           // 0xA0
    int TotalPointsLostToWipeouts;  // 0xA4
    int TotalPointsLostToResets;    // 0xA8
};

CHECK_OFFSET(tRiderStats, TricksAtLevel, 0x70);
CHECK_OFFSET(tRiderStats, BestTrick, 0x94);
CHECK_OFFSET(tRiderStats, TotalPointsLostToResets, 0xA8);
CHECK_SIZE(tRiderStats, 0xAC);

// Where awarded cash comes from.
enum eRiderMetrixCashSource {
    kRMCS_TrickSuccess = 0,
    kRMCS_BonusCash = 1,
    kRMCS_ComboBonus = 2,
    kRMCS_Collectible = 3,
    kRMCS_Mission = 4
};

// What is wrong with a spin (or right): the stick and the turn disagree.
enum eStyleType {
    keStyleType_None = 0,
    keStyleType_Stall = 1,
    keStyleType_OffAxis = 2,
    keStyleType_Inverted = 3,
    keStyleType_LateSpin = 4,
    keStyleType_LateFlip = 5
};

// The part of cRiderMetrix a replay keeps. "InitTrick" is how the trick in progress began, "CurTrick" what it has so
// far. A time or distance of -1 means: not doing that now.
struct cRiderMetrixState {
    enum { kTrickHistorySize = 10 };

    bool32 InitTrickIsFakie;         // 0x000
    bool32 InitTrickIsPipe;          // 0x004
    bool32 InitTrickIsLateSpin;      // 0x008
    int InitTrickRailslideMode;      // 0x00C eRailslideMode
    int InitTrickPressMode;          // 0x010 ePressMode
    float CurTrickPower;             // 0x014 what it adds to the boost bar; kTrickPowerToPointsScale points each
    float CurTrickPointMult;         // 0x018 the best multiplier collected during it
    float CurTrickStylePower;        // 0x01C
    int CurTrickRailslideMode;       // 0x020 eRailslideMode
    float CurTrickRailslideDist;     // 0x024
    int CurTrickPressMode;           // 0x028 ePressMode
    float CurTrickPressSec;          // 0x02C
    float CurTrickAirSec;            // 0x030
    float CurTrickSpinAng;           // 0x034 radians
    float CurTrickFlipAng;           // 0x038
    float CurGrabPowerPerTick;       // 0x03C
    float CurGrabHoldSec;            // 0x040
    float CurTrickTotalGrabHoldSec;  // 0x044
    float CurTrickMaxGrabHoldSec;    // 0x048
    int CurTrickNumGrabs;            // 0x04C
    int CurTrickNumTweaks;           // 0x050
    int CurTrickNumUbers;            // 0x054
    int CurTrickNumSuperUbers;       // 0x058
    bool32 CurTrickIsUber;           // 0x05C
    int CurTrickGrabList[3];         // 0x060 eTrickNameGrab
    float CurTrickUberGrindHoldSec;  // 0x06C
    int CurTrickUberGrind;           // 0x070 which of the four, 0 for none
    int CurTrickNumUberGrinds;       // 0x074
    float CurTrickHandplantHoldSec;  // 0x078
    int CurTrickHandplant;           // 0x07C eTrickNameHandplant
    int CurTrickNumHandplants;       // 0x080
    int CurTrickBonusPoints;         // 0x084 for holding something long
    int CurTrickBigAirBonusLevel;    // 0x088 the next entry of each bonus table
    int CurTrickLongGrabBonusLevel;  // 0x08C
    int CurTrickLongPressBonusLevel; // 0x090
    int CurTrickLongPlantBonusLevel; // 0x094
    int CurTrickLongRailBonusLevel;  // 0x098
    int NumCombos;                   // 0x09C tricks in the combo chain
    int ComboPoints;                 // 0x0A0
    float ComboResetDelay;           // 0x0A4 seconds on the ground until the chain is cashed in; -1: not running
    tTrickNameDef TrickHistory[kTrickHistorySize];  // 0x0A8 the last tricks: a repeat pays less
    int TrickHistoryPtr;             // 0x0F8
    tRiderStats Totals;              // 0x0FC
    float CurAvgSpeedCPS;            // 0x1A8
};

CHECK_OFFSET(cRiderMetrixState, CurTrickPower, 0x014);
CHECK_OFFSET(cRiderMetrixState, CurTrickGrabList, 0x060);
CHECK_OFFSET(cRiderMetrixState, ComboResetDelay, 0x0A4);
CHECK_OFFSET(cRiderMetrixState, TrickHistory, 0x0A8);
CHECK_OFFSET(cRiderMetrixState, Totals, 0x0FC);
CHECK_OFFSET(cRiderMetrixState, CurAvgSpeedCPS, 0x1A8);
CHECK_SIZE(cRiderMetrixState, 0x1AC);

// One rider's scoring: the trick in progress, the combo chain, the run's totals, and the effects that show them on the
// rider's HUD. The controls report what the rider does through the ev functions; each returns what it is worth on the
// boost bar.
class cRiderMetrix : public cRiderMetrixState {
public:
    cRider* Rider;                      // 0x1AC
    cHUDFX* HUDfx;                      // 0x1B0 null for a rider without a view
    int NumHUDfx;                       // 0x1B4
    unsigned int ActiveFXListCache[2];  // 0x1B8 a bit for each eHUDFXID on show
    bool32 IsActiveFXListCacheInvalid;  // 0x1C0
    float mPointsMultiplier;            // 0x1C4 all points (the half points cheat)
    int mPointsTotalInitial;            // 0x1C8

    cRiderMetrix() __asm__("__12cRiderMetrix");
    ~cRiderMetrix();
    static void operator delete(void* p) { operator_delete((int*)p); }
    void linkToRider(cRider* rider) __asm__("cRiderMetrix_linkToRider");
    void reset() __asm__("cRiderMetrix_reset");
    void resetTotals() __asm__("cRiderMetrix_resetTotals");
    void update() __asm__("cRiderMetrix_update");
    void setInitialPointsTotal(int pointsTotal) __asm__("cRiderMetrix_setInitialPointsTotal");
    void writeToReplayFrame(cBxReplayFrame* data) __asm__("cRiderMetrix_writeToReplayFrame");
    void readFromReplayFrame(cBxReplayFrame* data) __asm__("cRiderMetrix_readFromReplayFrame");

    cHUDFX* getHUDfx(int id) { return HUDfx ? &HUDfx[id] : 0; }
    void resetHUDfx() __asm__("cRiderMetrix_resetHUDfx");
    bool hasActiveHUDfx(int hudFXID) __asm__("cRiderMetrix_hasActiveHUDfx");

    // rsm is an eRailslideMode, press an ePressMode.
    float evTakeoff(bool isFakieTakeoff, bool isPipeTakeoff) __asm__("cRiderMetrix_evTakeoff");
    float evLand(bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand) __asm__("cRiderMetrix_evLand");
    float evReset(bool isUserReset) __asm__("cRiderMetrix_evReset");
    float evWipeout(bool isFrag) __asm__("cRiderMetrix_evWipeout");
    float evWipeoutRecover(bool isUserRecover) __asm__("cRiderMetrix_evWipeoutRecover");
    float evFinishRace() __asm__("cRiderMetrix_evFinishRace");
    float evGrabHold(int grabID) __asm__("cRiderMetrix_evGrabHold");
    float evReleaseGrab(int grabID) __asm__("cRiderMetrix_evReleaseGrab");
    float evSpin(float rad) __asm__("cRiderMetrix_evSpin");
    float evFlip(float rad) __asm__("cRiderMetrix_evFlip");
    float evRailSpin(float rad, int rsm) __asm__("cRiderMetrix_evRailSpin__FPvi");
    float evLateSpin(bool isFakieInit) __asm__("cRiderMetrix_evLateSpin");
    float evUberGrindStart(int grindID, int rsm) __asm__("cRiderMetrix_evUberGrindStart__FPvii");
    float evUberGrindEnd(int rsm) __asm__("cRiderMetrix_evUberGrindEnd");
    float evHandplantStart(eTrickNameHandplant plant) __asm__("cRiderMetrix_evHandplantStart");
    float evHandplantEnd() __asm__("cRiderMetrix_evHandplantEnd");
    float evPressStart(int pressMode) __asm__("cRiderMetrix_evPressStart");
    float evPressEnd() __asm__("cRiderMetrix_evPressEnd");
    float evPressPivot(int pressMode) __asm__("cRiderMetrix_evPressPivot");
    float evFrag() __asm__("cRiderMetrix_evFrag");
    float evCollectMultiplier(float factor) __asm__("cRiderMetrix_evCollectMultiplier");
    float evCheckpoint(int sec) __asm__("cRiderMetrix_evCheckpoint");
    float evSplitTime(int sec) __asm__("cRiderMetrix_evSplitTime");
    float evSplitPoints(int points) __asm__("cRiderMetrix_evSplitPoints");
    float evAddPoints(int trickPoints) __asm__("cRiderMetrix_evAddPoints");
    float evAddCash(eRiderMetrixCashSource source, int money) __asm__("cRiderMetrix_evAddCash");
    float evAutoResetSurface() __asm__("cRiderMetrix_evAutoResetSurface__FPv");
    float evDangerLevelChange(int newDangerLevel) __asm__("cRiderMetrix_evDangerLevelChange__FPv");
    float evDangerFail() __asm__("cRiderMetrix_evDangerFail");
    float evMissionStart() __asm__("cRiderMetrix_evMissionStart");
    float evMissionSuccess(int money) __asm__("cRiderMetrix_evMissionSuccess");

private:
    void removeHUDfx(eHUDFXID hfx) __asm__("cRiderMetrix_removeHUDfx");
    int addHUDfx(eHUDFXID hfx, const char* displayStr, float decayTime, int data) __asm__("cRiderMetrix_addHUDfx");
    int addHUDfx(eHUDFXID hfx, int displayInt, float decayTime, int data) __asm__("cRiderMetrix_addHUDfx1");
    int allocHUDfx(eHUDFXID hfx) __asm__("cRiderMetrix_allocHUDfx");
    void updateStaticHUD() __asm__("cRiderMetrix_updateStaticHUD");

    void resetCurTrick() __asm__("cRiderMetrix_resetCurTrick");
    float getCurTrickPower() const __asm__("cRiderMetrix_getCurTrickPower__FPv");
    int getCurTrickPoints() const __asm__("cRiderMetrix_getCurTrickPoints");
    int getCurTrickPointsWithMult() const __asm__("cRiderMetrix_getCurTrickPointsWithMult");
    int getCurTrickStyleSubPoints() const __asm__("cRiderMetrix_getCurTrickStyleSubPoints");
    void addGrab(int grabID) __asm__("cRiderMetrix_addGrab");
    int updateBonusLevelAndCalcPoints(int& curBonusLevel, float curMeasure, const tHoldBonusDB* pBonusDB,
                                      eHUDFXID hfxAdvance) __asm__("cRiderMetrix_updateBonusLevelAndCalcPoints");
    int calcTrickLevel(int trickPoints) const __asm__("cRiderMetrix_calcTrickLevel");

    void earnName(bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand) __asm__("cRiderMetrix_earnName");
    float earnNameAndPoints(bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand, bool isTakeoff)
        __asm__("cRiderMetrix_earnNameAndPoints");
    int losePoints() __asm__("cRiderMetrix_losePoints");
    bool buildTrickName(tTrickNameDef& tn, bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand)
        __asm__("cRiderMetrix_buildTrickName");
    int checkForMonsterTrick(tTrickNameDef& tn) __asm__("cRiderMetrix_checkForMonsterTrick");
    void addTrick(const tTrickNameDef* td, bool isRepeat) __asm__("cRiderMetrix_addTrick");
    int addToHistory(const tTrickNameDef* tn) __asm__("cRiderMetrix_addToHistory");

    void resetComboChain() __asm__("cRiderMetrix_resetComboChain");
    void addToComboChain(int points) __asm__("cRiderMetrix_addToComboChain");
    void cancelComboChainReset() __asm__("cRiderMetrix_cancelComboChainReset");
    void delayComboChainReset(float delaySec) __asm__("cRiderMetrix_delayComboChainReset");
    void earnComboChain() __asm__("cRiderMetrix_earnComboChain");
};

CHECK_OFFSET(cRiderMetrix, Rider, 0x1AC);
CHECK_OFFSET(cRiderMetrix, mPointsMultiplier, 0x1C4);
CHECK_SIZE(cRiderMetrix, 0x1CC);

// The words of a trick's name, by tTrickNameDef's fields.
extern const char* gStrTrickNameRail[];
extern const char* gStrTrickNameRailspin[];
extern const char* gStrTrickNameTakeoff[];
extern const char* gStrTrickNameOrient[];
extern const char* gStrTrickNameSpin[];
extern const char* gStrTrickNameReps[];
extern const char* gStrTrickNameFlip[];
extern const char* gStrTrickNameSpecial[];
extern const char* gStrTrickNamePostspin[];
extern const char* gStrTrickNameUberGrind[];
extern const char* gStrTrickNameGrab[];
extern const char* gStrTrickNameTolate[2];
extern const char* gStrTrickNameHandplant[];
extern const char* gStrTrickNamePress[];
extern const char* gStrTrickNameLand[];
extern const char* gStrTrickNameMonster[];

// [half turns][flips]: tTrickNameDef::special off a kicker, and from wall to wall. BS turns count from 14 on,
// back flips from 5.
extern const unsigned char gKickerSpecial[][11];
extern const unsigned char gWallSpecial[][11];

extern const tHoldBonusDB kBigAirBonusDB[];
extern const tHoldBonusDB kLongGrabBonusDB[];
extern const tHoldBonusDB kLongPressBonusDB[];
extern const tHoldBonusDB kLongPlantBonusDB[];
extern const tHoldBonusDB kLongRailBonusDB[];
extern const tMonsterTrick gMonsterComboTable[];
extern char gGenIntStr_gQuickBuf[];

const char* gGetGrabName(int grabID) __asm__("gGetGrabName");
void gGenTrickName(char* destBuf, const tTrickNameDef* name, int bufSize) __asm__("gGenTrickName");
void gGenMonsterTrickReqName(char* destBuf, int mt, int bufSize) __asm__("gGenMonsterTrickReqName");

#endif
