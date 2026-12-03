#include "common.h"
#include "be/beinterface.h"
#include "vtable.h"
#include "ui/uiengine.h"
#include "main/ssxapp.h"
#include "be/beintplayer.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "util/locale.h"
#include "fe/festaterewards.h"
//100%
INCLUDE_ASM("seg/seg_CF758", setChallengeName);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_CE758(void* be, int kind) __asm__("cBE_getInterface__Fv");
void cUIText_setAsciiString(cUIText* text, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern "C" const char* cBENewRaceInterface_getLocationName(void* iface, int track);
extern "C" void strcpy3(void* dst, void* src);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...)
extern "C" void sprintf1_CE758(void* dst, void* fmt, ...) __asm__("sprintf1");
extern "C" void cUIText_setUnicodeString(cUIText* text, void* str);

struct sReq_CE758
{
    signed char type;
    signed char track;
};
extern sReq_CE758 gMedalsInfo_CE758[][4][5] __asm__("gMedalsInfo");

extern char str_kT_OVRCMNEarnings[];
extern char str_kT_OVRCMNCollectibles[];
extern char str_kT_TITLEBigChallenges[];
extern char str_Happiness_pct_s[];
extern char str_Ruthless_pct_s[];
extern char str_Throne_pct_s[];
extern char str_kT_cmnRaceCaps[];
extern char str_Happiness_Jam[];
extern char str_Ruthless_Jam[];
extern char str_Throne_Jam[];
extern char str_kT_EventPk1Race[];
extern char str_kT_EventPk2Race[];
extern char str_kT_EventAllPeakRace[];
extern char str_kT_EventPk1Jam[];
extern char str_kT_EventPk2Jam[];
extern char str_kT_EventAllPeakJam[];

struct sVEntry_CE758 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

static inline unsigned short* Loc_CE758(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVEntry_CE758* vt = (sVEntry_CE758*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(key));
#else
    return obj->getStringByHash(GetHashValue32(key));
#endif /* RETAIL_VTABLES */
}

/**
 * Sets a text widget to the name of one entry of a peak's challenge table (gMedalsInfo).
 *
 * Kind 3 gives "kT_OVRCMNEarnings"; kind 2 gives "kT_OVRCMNCollectibles" for entry 0 and
 * "kT_TITLEBigChallenges" otherwise. Other kinds look up the entry's type: 4 is the peak's
 * "Happiness/Ruthless/Throne %s" with the localised "kT_cmnRaceCaps", 5 the peak's "... Jam", 6 to 11 the peak
 * race and jam event names ("kT_EventPk1Race" and so on), and any other type the name of the entry's location.
 *
 * @param text  the text widget to set
 * @param peak  the peak, 0 to 2
 * @param kind  the table group, 0 to 3
 * @param idx   the entry within the group, 0 to 4
 */
extern "C" void setChallengeName(cUIText* text, int peak, int kind, int idx)
{
    if (kind == kTROPHY_EARNINGS) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_OVRCMNEarnings));
        return;
    }
    if (kind == kTROPHY_EXPLORE) {
        if (idx == 0) {
            cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_OVRCMNCollectibles));
        } else {
            cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_TITLEBigChallenges));
        }
        return;
    }
    void* iface = cBE_getInterface_CE758(cBE_getBE(), 0);
    int type = gMedalsInfo_CE758[peak][kind][idx].type;
    int track = gMedalsInfo_CE758[peak][kind][idx].track;
    if (type == kGAMEEVENT_RIVALTIME) {
        unsigned short buf[200];
        unsigned short fmt[32];
        if (peak == kPEAK_1) {
            strcpy3(fmt, str_Happiness_pct_s);
        } else if (peak == kPEAK_2) {
            strcpy3(fmt, str_Ruthless_pct_s);
        } else if (peak == kPEAK_3) {
            strcpy3(fmt, str_Throne_pct_s);
        }
        sprintf1_CE758(buf, fmt, Loc_CE758(str_kT_cmnRaceCaps));
        cUIText_setUnicodeString(text, buf);
    } else if (type == kGAMEEVENT_RIVALPOINTS) {
        if (peak == kPEAK_1) {
            cUIText_setAsciiString(text, str_Happiness_Jam);
        } else if (peak == kPEAK_2) {
            cUIText_setAsciiString(text, str_Ruthless_Jam);
        } else if (peak == kPEAK_3) {
            cUIText_setAsciiString(text, str_Throne_Jam);
        }
    } else if (type == kGAMEEVENT_TIME_PEAK1) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_EventPk1Race));
    } else if (type == kGAMEEVENT_TIME_PEAK2) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_EventPk2Race));
    } else if (type == kGAMEEVENT_TIME_PEAK3) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_EventAllPeakRace));
    } else if (type == kGAMEEVENT_POINTS_PEAK1) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_EventPk1Jam));
    } else if (type == kGAMEEVENT_POINTS_PEAK2) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_EventPk2Jam));
    } else if (type == kGAMEEVENT_POINTS_PEAK3) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_EventAllPeakJam));
    } else {
        cUIText_setAsciiString(text, cBENewRaceInterface_getLocationName(iface, track));
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_CF758", setChallengeStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int cBEEconInterface_getTotalMoneyEarned(void* econ, int a, int b)
    __asm__("cBEEconInterface_getTotalMoneyEarned__FPvii");
extern "C" const char* getDollarString_price(int price) __asm__("getDollarString");
extern "C" int sprintf2(void* buf, const char* fmt, ...);
extern "C" int sprintf(char* buf, const char* fmt, ...);
// PORT: SN soft-float float->double helper called by name
extern "C" double fptodp(float f);
extern "C" int cBEMissionInterface_getTotalCollectForPeak(void* iface, int peak);
extern "C" int cBEMissionInterface_getCurrentCollectForPeak1(void* iface, int a, int b, int peak);
extern "C" int cBEMissionInterface_getNumberMissionsOnPeak(void* iface, int peak);
extern "C" int cBEMissionInterface_getNumberCompletedMissionsOnPeakByChar(void* iface, int a, int b, int peak);
extern "C" unsigned int cBERewardInterface_getTrackHighScore(void* self, int b, int c, int d, int e);
extern char str_pct_S[];
extern char str_kT_CMNYouEarnedNum[];
extern char str_kT_CMNColllectNum[];
extern char str_kT_CMNChalCompNum[];
extern char str_pct_02_0f_pct_02_0f[];
extern char str_kT_OVRCMNYourBestTime[];
extern char str_kT_OVRCMNYourBestScore[];

static inline unsigned int udiv_CE758(unsigned int a, unsigned int b)
{
    return a / b;
}

static inline unsigned int umod_CE758(unsigned int a, unsigned int b)
{
    return a % b;
}

/**
 * Sets a trophy-room text to one challenge statistic of a rider: best time, best score, collectibles,
 * missions or money.
 *
 * Kinds: 0 best time (minutes:seconds) and 1 best score for the peak's challenge @p idx, 2 collectibles found
 * (@p idx 0) or missions completed, 3 total money earned.
 *
 * @param text  the text widget to set
 * @param profileIndex  the profile index (On Tour iProfileIndex)
 * @param characterID  the character (On Tour eBECharacters iCharacterID)
 * @param peak  the peak (On Tour eBEPeakID)
 * @param kind  which statistic (above)
 * @param idx  the challenge index, or 0 for collectibles and anything else for missions
 */
extern "C" void setChallengeStats(cUIText* text, int profileIndex, int characterID, int peak, int kind, int idx)
{
    unsigned short buf[100];
    char num[200];
    void* reward = cBE_getInterface_CE758(cBE_getBE(), 13);
    if (kind == 3) {
        int money = cBEEconInterface_getTotalMoneyEarned(cBE_getInterface_CE758(cBE_getBE(), 11), profileIndex, characterID);
        unsigned short* fmt = Loc_CE758(str_kT_CMNYouEarnedNum);
        sprintf2(num, str_pct_S, getDollarString_price(money));
        if (fmt != 0) {
            sprintf1_CE758(buf, fmt, num);
            cUIText_setUnicodeString(text, buf);
        }
    } else if (kind == 2) {
        void* iface = cBE_getInterface_CE758(cBE_getBE(), 10);
        if (idx == 0) {
            int total = cBEMissionInterface_getTotalCollectForPeak(iface, peak);
            int current = cBEMissionInterface_getCurrentCollectForPeak1(iface, profileIndex, characterID, peak);
            unsigned short* fmt = Loc_CE758(str_kT_CMNColllectNum);
            if (fmt != 0) {
                sprintf1_CE758(buf, fmt, current, total);
                cUIText_setUnicodeString(text, buf);
            }
        } else {
            int total = cBEMissionInterface_getNumberMissionsOnPeak(iface, peak);
            int current = cBEMissionInterface_getNumberCompletedMissionsOnPeakByChar(iface, profileIndex, characterID, peak);
            unsigned short* fmt = Loc_CE758(str_kT_CMNChalCompNum);
            if (fmt != 0) {
                sprintf1_CE758(buf, fmt, current, total);
                cUIText_setUnicodeString(text, buf);
            }
        }
    } else if (kind == 0) {
        int track = gMedalsInfo_CE758[peak][kind][idx].track;
        int type = gMedalsInfo_CE758[peak][kind][idx].type;
        unsigned int time = cBERewardInterface_getTrackHighScore(reward, profileIndex, characterID, type, track);
        unsigned int min = udiv_CE758(time, 60);
        unsigned int sec = umod_CE758(time, 60);
        sprintf(num, str_pct_02_0f_pct_02_0f, fptodp((float)(int)min), fptodp((float)(int)sec));
        unsigned short* fmt = Loc_CE758(str_kT_OVRCMNYourBestTime);
        if (fmt != 0) {
            sprintf1_CE758(buf, fmt, num);
            cUIText_setUnicodeString(text, buf);
        }
    } else if (kind == 1) {
        int track = gMedalsInfo_CE758[peak][kind][idx].track;
        int type = gMedalsInfo_CE758[peak][kind][idx].type;
        int current = cBERewardInterface_getTrackHighScore(reward, profileIndex, characterID, type, track);
        unsigned short* fmt = Loc_CE758(str_kT_OVRCMNYourBestScore);
        if (fmt != 0) {
            sprintf1_CE758(buf, fmt, current);
            cUIText_setUnicodeString(text, buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_CF758", getChallengeMedal);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_ED90(void* be, int kind) __asm__("cBE_getInterface__Fv");
signed char cBERewardInterface_getTrackMedal(void* self, int a, int b, int track, int kind)
    __asm__("cBERewardInterface_getTrackMedal__FPviiii");
extern "C" int cBERewardInterface_getEarningsMedal(void* self, int a, int b, int kind);
extern "C" int cBERewardInterface_getCollectiblesMedal(void* self, int a, int b, int kind);
extern "C" int cBERewardInterface_getBigChallengesMedal(void* self, int a, int b, int kind);
struct sReq_ED90
{
    signed char track;
    signed char kind;
};
extern sReq_ED90 gMedalsInfo_ED90[][4][5] __asm__("gMedalsInfo");

/**
 * Returns the medal a profile's character has earned in one challenge of a peak's trophy list.
 *
 * Asks reward interface 13 (cBE_getInterface): trophy type 2 gives the collectibles medal for entry 0
 * (cBERewardInterface_getCollectiblesMedal) and the big-challenges medal otherwise
 * (cBERewardInterface_getBigChallengesMedal); type 3 gives the earnings medal (cBERewardInterface_getEarningsMedal);
 * types 0 and 1 look up the entry in gMedalsInfo[peak][type][entry] and return cBERewardInterface_getTrackMedal for its
 * track and kind. Declared void here, but every path ends in the getter's call, whose result the callers read
 * (cFEStateTrophyRoom_updateBigArt, cFEStatePeakRoom_updateMedalsList, cFEStateMountainRoom_updateMarkers).
 *
 * @param profileIndex  profile (user) index
 * @param charId  character id
 * @param peakNum  peak number
 * @param trophyType  trophy type (0, 1 track challenges; 2 collectibles / big challenges; 3 earnings)
 * @param challengeIndex  challenge index within the trophy type
 */
extern "C" void getChallengeMedal(int profileIndex, int charId, int peakNum, int trophyType, int challengeIndex)
{
    void* rewardIface = cBE_getInterface_ED90(cBE_getBE(), 13);
    if (trophyType == 2)
    {
        if (challengeIndex == 0)
        {
            cBERewardInterface_getCollectiblesMedal(rewardIface, profileIndex, charId, peakNum);
            return;
        }
        cBERewardInterface_getBigChallengesMedal(rewardIface, profileIndex, charId, peakNum);
        return;
    }
    if (trophyType != 3)
    {
        int kind = gMedalsInfo_ED90[peakNum][trophyType][challengeIndex].kind;
        int track = gMedalsInfo_ED90[peakNum][trophyType][challengeIndex].track;
        cBERewardInterface_getTrackMedal(rewardIface, profileIndex, charId, track, kind);
        return;
    }
    cBERewardInterface_getEarningsMedal(rewardIface, profileIndex, charId, peakNum);
}
#endif

//100%
INCLUDE_ASM("seg/seg_CF758", cFEStateRewardGalleryBase_cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" signed char cFECustom_getPlayerCtrlMask(void* mgr, int player);
signed char cBENewPlayerInterface_getPlayerCharID(void* self, int index)
    __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
int cBELibrary_getRiderIndex(int flag);
extern "C" int cBENewPlayerInterface_getLastHub(void* self, int index);
extern "C" int cBEEconInterface_getMoney(void* self, int a, int b);

/**
 * Constructs the reward gallery base state for a player.
 *
 * Runs cUIState_cUIState, sets mHashName to 47 and installs cFEStateRewardGalleryBase_vtbl; stores mUserNum and its
 * controller mask (cFECustom_getPlayerCtrlMask) in mCtrlBits, mRewardType = @p rewardType, 4 rows by 8 columns
 * (mMaxRewardRows, mMaxRewardColumns) and mIconsFileIndex = -2, and clears the loading state, counts, highlighter
 * offsets, menu and text pointers and the 4 x 8 icon and icon-back tables. mCharID comes from new-player interface 1
 * (cBENewPlayerInterface_getPlayerCharID). With @p inStore set (opened in a store) mStoreNum follows the player's last
 * hub (cBENewPlayerInterface_getLastHub: 17-18 -> 1, 19-20 -> 2, 21 -> 3, else 1); otherwise it is -1. Then it calls
 * the interface's virtual slot 2 and reads mMoney from economy interface 11 (cBEEconInterface_getMoney). The poster,
 * trading card, concept art, video, toy and cheat character galleries call it as their base constructor.
 *
 * @param engine      the UI engine
 * @param player      user number
 * @param inStore     non-zero when the gallery is opened from a store (lodge)
 * @param rewardType  reward type (3-8 from the subclasses)
 */
cFEStateRewardGalleryBase::cFEStateRewardGalleryBase(cUIEngine* engine, signed char player, int inStore, int rewardType)
    : cFEState(engine)
{
    int i;
    int j;
    mHashName = 47;
    mUserNum = player;
    mCtrlBits = cFECustom_getPlayerCtrlMask((void*)mpEngine->mpCustom, player);
    mRewardType = rewardType;
    mMaxRewardRows = 4;
    mMaxRewardColumns = 8;
    mIconsFileIndex = -2;
    mLoadingState = 0;
    mFirstVisibleRow = 0;
    mpMenu = 0;
    mpHilighter = 0;
    mHorizHilighterOffset = 0;
    mVertHilighterOffset = 0;
    mpSelected = 0;
    mpHelpText = 0;
    mpPageNumberText = 0;
    mpRewardNameText = 0;
    mpRewardCostText = 0;
    mpAvailableCashText = 0;
    mpNumRewards = 0;
    mpTotalRewards = 0;
    mpArrowUp = 0;
    mpArrowDown = 0;
    mNumTotalRewards = 0;
    mNumUnlockedRewards = 0;
    mNumIcons = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            mpIcons[i][j] = 0;
            mpIconBacks[i][j] = 0;
        }
    }
    cBEInterface* iface = cBE_getInterface_ED90(cBE_getBE(), 1);
    mCharID = cBENewPlayerInterface_getPlayerCharID(iface, mUserNum);
    if (inStore != 0) {
        switch (cBENewPlayerInterface_getLastHub(iface, cBELibrary_getRiderIndex(mUserNum))) {
        case kLOCATION_HUB_A: mStoreNum = 1; break;
        case kLOCATION_HUB_B: mStoreNum = 1; break;
        case kLOCATION_HUB_C: mStoreNum = 2; break;
        case kLOCATION_HUB_D: mStoreNum = 2; break;
        case kLOCATION_HUB_E: mStoreNum = 3; break;
        default: mStoreNum = 1; break;
        }
    } else {
        mStoreNum = -1;
    }
    iface->discard();
    mMoney = cBEEconInterface_getMoney(cBE_getInterface_ED90(cBE_getBE(), 11), mUserNum, mCharID);
}
#endif
