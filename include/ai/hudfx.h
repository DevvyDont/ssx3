#ifndef AI_HUDFX_H
#define AI_HUDFX_H

#include "layout.h"

// A HUD effect of a rider's score (cRiderMetrix::HUDfx). Below kHFX_UniqueFXNum an effect has the slot of its own
// number; the others share the slots after those. EA's names and values.
enum eHUDFXID {
    kHFX_TrickName = 0,
    kHFX_PotentialPoints = 1,        // the trick in progress
    kHFX_PotentialBonusPoints = 2,   // its bonus and style points
    kHFX_PotentialComboPoints = 3,
    kHFX_TrickMultiplier = 4,
    kHFX_PotentialPower = 5,         // the boost bar with what the trick would add
    kHFX_CurrentPower = 6,           // the boost bar
    kHFX_TotalPoints = 7,
    kHFX_BuildUber = 8,
    kHFX_UberState = 9,
    kHFX_AirUber = 10,
    kHFX_WipeoutRecover = 11,
    kHFX_StyleMeter = 12,            // the dial shown while winding up and spinning
    kHFX_StylePointer = 13,          // the stick on it
    kHFX_StyleLabel = 14,
    kHFX_StyleMultiplier = 15,
    kHFX_StyleZoneR = 16,            // its eight directions
    kHFX_StyleZoneUR = 17,
    kHFX_StyleZoneU = 18,
    kHFX_StyleZoneUL = 19,
    kHFX_StyleZoneL = 20,
    kHFX_StyleZoneDL = 21,
    kHFX_StyleZoneD = 22,
    kHFX_StyleZoneDR = 23,
    kHFX_CashOrPointsAdded = 24,
    kHFX_TotalCash = 25,
    kHFX_MissionStart = 26,
    kHFX_MissionSuccess = 27,
    kHFX_EarnAirTimePoints = 28,
    kHFX_EarnLongRailPoints = 29,
    kHFX_EarnLongPressPoints = 30,
    kHFX_EarnLongHandplantPoints = 31,
    kHFX_EarnLongGrabPoints = 32,
    kHFX_EarnWipeoutRecover = 33,
    kHFX_UniqueFXNum = 34,
    kHFX_EarnPoints = 35,
    kHFX_EarnRepeatPoints = 36,
    kHFX_LosePoints = 37,
    kHFX_EarnComboPoints = 38,
    kHFX_LoseComboBonusPoints = 39,
    kHFX_LoseBonusPoints = 40,
    kHFX_CheckpointTime = 41,
    kHFX_SplitTime = 42,
    kHFX_SplitPoints = 43,
    kHFX_Frag = 44,
    kHFX_Death = 45,
    kHFX_EarnBonusCash = 46,
    kHFX_EarnTrickPointCash = 47,
    kHFX_EarnComboCash = 48,
    kHFX_EarnCollectible = 49,
    kHFX_EarnMonsterTrick = 50,
    kHFX_WrongWay = 51,
    kHFX_Null = 52                   // a free slot
};

// One effect on the rider's HUD: a text or a number, for a time or with a position of its own.
struct cHUDFX {
    eHUDFXID ID;                    // 0x000
    float MaxDecay;                 // 0x004 seconds it stays; -1: until it is removed
    float CurDecay;                 // 0x008 seconds gone; for setAsync the position, negated
    int Data;                       // 0x00C
    int AdditionalData;             // 0x010
    int DisplayInt;                 // 0x014
    char DisplayStr[128];           // 0x018
    int SlotID;                     // 0x098

    cHUDFX() __asm__("cHUDFX_cHUDFX");

    void set(eHUDFXID id, const char* displayStr, float decayTime, int data) __asm__("cHUDFX_set");
    void set(eHUDFXID id, int displayInt, float decayTime, int data) __asm__("cHUDFX_set1");
    // An effect without a time of its own: the caller moves animPercent (0 to 1).
    void setAsync(eHUDFXID id, const char* displayStr, float animPercent, int data) __asm__("cHUDFX_setAsync1");
    void setAsync(eHUDFXID id, int displayInt, float animPercent, int data) __asm__("cHUDFX_setAsync");
    void setAdditionalData(int additionaldata) { AdditionalData = additionaldata; }
    void setSlotID(int slotID) { SlotID = slotID; }
    void update() __asm__("cHUDFX_update");
    void expire() { ID = kHFX_Null; }

    eHUDFXID getID() const { return ID; }
    int getDisplayInt() const { return DisplayInt; }
    float getAnimPercent() const { return CurDecay / MaxDecay; }
    int getData() const { return Data; }
    bool isExpired() const { return ID == kHFX_Null; }

    void copyDispStr(const char* s) __asm__("cHUDFX_copyDispStr");
};

CHECK_OFFSET(cHUDFX, ID, 0x000);
CHECK_OFFSET(cHUDFX, MaxDecay, 0x004);
CHECK_OFFSET(cHUDFX, CurDecay, 0x008);
CHECK_OFFSET(cHUDFX, Data, 0x00C);
CHECK_OFFSET(cHUDFX, AdditionalData, 0x010);
CHECK_OFFSET(cHUDFX, DisplayInt, 0x014);
CHECK_OFFSET(cHUDFX, DisplayStr, 0x018);
CHECK_OFFSET(cHUDFX, SlotID, 0x098);
CHECK_SIZE(cHUDFX, 0x9C);

#endif
