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
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintmission.h"
#include "fe/fecustom.h"
#include "ui/uitext.h"
//100%
INCLUDE_ASM("seg/seg_CF758", setChallengeName);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void strcpy3(void* dst, void* src);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...)
extern "C" void sprintf1_CE758(void* dst, void* fmt, ...) __asm__("sprintf1");

struct sReq_CE758
{
    signed char type;
    signed char track;
};
extern sReq_CE758 gMedalsInfo_CE758[][4][5] __asm__("gMedalsInfo");

extern char str_Happiness_pct_s[];
extern char str_Ruthless_pct_s[];
extern char str_Throne_pct_s[];
extern char str_Happiness_Jam[];
extern char str_Ruthless_Jam[];
extern char str_Throne_Jam[];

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
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNEarnings"));
        return;
    }
    if (kind == kTROPHY_EXPLORE) {
        if (idx == 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollectibles"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_TITLEBigChallenges"));
        }
        return;
    }
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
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
        sprintf1_CE758(buf, fmt, Loc_CE758("kT_cmnRaceCaps"));
        text->setUnicodeString(buf);
    } else if (type == kGAMEEVENT_RIVALPOINTS) {
        if (peak == kPEAK_1) {
            text->setAsciiString(str_Happiness_Jam);
        } else if (peak == kPEAK_2) {
            text->setAsciiString(str_Ruthless_Jam);
        } else if (peak == kPEAK_3) {
            text->setAsciiString(str_Throne_Jam);
        }
    } else if (type == kGAMEEVENT_TIME_PEAK1) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk1Race"));
    } else if (type == kGAMEEVENT_TIME_PEAK2) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk2Race"));
    } else if (type == kGAMEEVENT_TIME_PEAK3) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventAllPeakRace"));
    } else if (type == kGAMEEVENT_POINTS_PEAK1) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk1Jam"));
    } else if (type == kGAMEEVENT_POINTS_PEAK2) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk2Jam"));
    } else if (type == kGAMEEVENT_POINTS_PEAK3) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventAllPeakJam"));
    } else {
        text->setAsciiString((const char*)iface->getLocationName(track));
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_CF758", setChallengeStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" const char* getDollarString_price(int price) __asm__("getDollarString");
extern "C" void sprintf2(void* buf, const char* fmt, ...);
extern "C" int sprintf(char* buf, const char* fmt, ...);
// PORT: SN soft-float float->double helper called by name
extern "C" double fptodp(float f);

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
    cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    if (kind == 3) {
        int money = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getTotalMoneyEarned(profileIndex, characterID);
        unsigned short* fmt = Loc_CE758("kT_CMNYouEarnedNum");
        sprintf2(num, "%S", getDollarString_price(money));
        if (fmt != 0) {
            sprintf1_CE758(buf, fmt, num);
            text->setUnicodeString(buf);
        }
    } else if (kind == 2) {
        cBEMissionInterface* iface = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
        if (idx == 0) {
            int total = iface->getTotalCollectForPeak(peak);
            int current = iface->getCurrentCollectForPeak1(profileIndex, characterID, peak);
            unsigned short* fmt = Loc_CE758("kT_CMNColllectNum");
            if (fmt != 0) {
                sprintf1_CE758(buf, fmt, current, total);
                text->setUnicodeString(buf);
            }
        } else {
            int total = iface->getNumberMissionsOnPeak(peak);
            int current = iface->getNumberCompletedMissionsOnPeakByChar(profileIndex, characterID, peak);
            unsigned short* fmt = Loc_CE758("kT_CMNChalCompNum");
            if (fmt != 0) {
                sprintf1_CE758(buf, fmt, current, total);
                text->setUnicodeString(buf);
            }
        }
    } else if (kind == 0) {
        int track = gMedalsInfo_CE758[peak][kind][idx].track;
        int type = gMedalsInfo_CE758[peak][kind][idx].type;
        unsigned int time = reward->getTrackHighScore(profileIndex, characterID, type, track);
        unsigned int min = udiv_CE758(time, 60);
        unsigned int sec = umod_CE758(time, 60);
        sprintf(num, "%02.0f:%02.0f", fptodp((float)(int)min), fptodp((float)(int)sec));
        unsigned short* fmt = Loc_CE758("kT_OVRCMNYourBestTime");
        if (fmt != 0) {
            sprintf1_CE758(buf, fmt, num);
            text->setUnicodeString(buf);
        }
    } else if (kind == 1) {
        int track = gMedalsInfo_CE758[peak][kind][idx].track;
        int type = gMedalsInfo_CE758[peak][kind][idx].type;
        int current = reward->getTrackHighScore(profileIndex, characterID, type, track);
        unsigned short* fmt = Loc_CE758("kT_OVRCMNYourBestScore");
        if (fmt != 0) {
            sprintf1_CE758(buf, fmt, current);
            text->setUnicodeString(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_CF758", getChallengeMedal);
#ifdef SKIP_ASM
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
 * track and kind. cFEStateTrophyRoom_updateBigArt, cFEStatePeakRoom_updateMedalsList and
 * cFEStateMountainRoom_updateMarkers read it.
 *
 * @param profileIndex  profile (user) index
 * @param charId  character id
 * @param peakNum  peak number
 * @param trophyType  trophy type (0, 1 track challenges; 2 collectibles / big challenges; 3 earnings)
 * @param challengeIndex  challenge index within the trophy type
 * @return the medal
 */
extern "C" int getChallengeMedal(int profileIndex, int charId, int peakNum, int trophyType, int challengeIndex)
{
    cBERewardInterface* rewardIface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    if (trophyType == 2)
    {
        if (challengeIndex == 0)
        {
            return rewardIface->getCollectiblesMedal(profileIndex, charId, peakNum);
        }
        return rewardIface->getBigChallengesMedal(profileIndex, charId, peakNum);
    }
    int medal;
    if (trophyType != 3)
    {
        int kind = gMedalsInfo_ED90[peakNum][trophyType][challengeIndex].kind;
        int track = gMedalsInfo_ED90[peakNum][trophyType][challengeIndex].track;
        medal = rewardIface->getTrackMedal(profileIndex, charId, track, kind);
    }
    else
    {
        medal = rewardIface->getEarningsMedal(profileIndex, charId, peakNum);
    }
    return medal;
}
#endif

//100%
INCLUDE_ASM("seg/seg_CF758", cFEStateRewardGalleryBase_cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int cBELibrary_getRiderIndex(int flag);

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
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(player);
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
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    mCharID = iface->getPlayerCharID(mUserNum);
    if (inStore != 0) {
        switch (iface->getLastHub(cBELibrary_getRiderIndex(mUserNum))) {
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
    mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, mCharID);
}
#endif
