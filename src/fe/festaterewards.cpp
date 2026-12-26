#include "common.h"
#include "ui/uimenu.h"
#include "ui/uithing.h"
#include "ui/uigroup.h"
#include "ui/uipair.h"
#include "ui/uitext.h"
#include "ui/uivector.h"
#include "util/locale.h"
#include "bx/math3d.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "fe/uistatebuypopup.h"
#include "fe/festatenethelppopup.h"
#include "fe/keyboardpopup.h"
#include "fe/screenpopup.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "be/beintoption.h"
#include "fe/fecustom.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharequip.h"
#include "fe/festatenet.h"
#include "fe/festaterewards.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "main/all_in_one_main.h"
#include "seg/libgcc.h"
#include "util/bxps2memcard.h"
#include "placementnew.h"
#include "be/beintplayer.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "be/beintecon.h"
#include "be/beintmission.h"
#include "be/belibrary.h"
#include "ealib/shape.h"
#include "be/berewarddb.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/festatevideoplayer.h"
#include "ui/uiicon.h"
#include "fe/festatepreviewreward.h"
#include "render/ps2graphicsman.h"
#include "fe/feboltfilemanager.h"
#include "sound/audiointerface.h"
#include "movie/movieplayer.h"
#include "fe/festatetrophyroom.h"
#include "fe/festatepeakroom.h"
#include "fe/festatemountainroom.h"
#include "be/beintstat.h"
#include "movie/mcoverlaymanager.h"
#include "fe/festatelogin.h"
#include "fe/festaterelogin.h"
#include "fe/fememcard.h"
#include "fe/festaterewardsroom.h"
#include "online/onlineevent.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "fe/festateoptionssound.h"
#include "replay/replay.h"
#include "fe/festatenetconfig.h"
#include "fe/festateonlinemainmenu.h"

//100%
INCLUDE_ASM("fe/festaterewards", countPeakEvents);
#ifdef SKIP_ASM
struct sPopupSlot_E6F0 {
    signed char id;
    signed char pad;
};

extern sPopupSlot_E6F0 gMedalsInfo[][4][5];

/**
 * Counts the events listed for one peak of one mountain in the event table gMedalsInfo.
 *
 * Looks at the five entries gMedalsInfo[@p mountain][@p peak][0..4] and counts them up to the first whose first byte (the event's
 * track/kind selector) is negative. Used by the trophy room (cFEStateTrophyRoom::onWidgetCreate) and the lodge
 * (cFEStatePeakRoom::updateMedalsList) to size their event rows.
 *
 * @param mountain  the mountain (0..2)
 * @param peak  the peak (0..3)
 * @return the number of events before the first terminator (0..5)
 */
extern "C" int countPeakEvents(int mountain, int peak)
{
    int n = 0;
    for (int i = 0; i < 5; i++) {
        if (gMedalsInfo[mountain][peak][i].id >= 0) {
            n++;
        } else {
            break;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setChallengeName);
#ifdef SKIP_ASM
struct cUIText;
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

static inline unsigned short* Loc_CE758(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(key));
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
INCLUDE_ASM("fe/festaterewards", setChallengeStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void sprintf2(void* buf, const char* fmt, ...);
// PORT: SN soft-float float->double helper called by name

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
        sprintf2(num, "%S", getDollarString(money));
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
INCLUDE_ASM("fe/festaterewards", getChallengeMedal);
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
 * (cBERewardInterface::getCollectiblesMedal) and the big-challenges medal otherwise
 * (cBERewardInterface::getBigChallengesMedal); type 3 gives the earnings medal (cBERewardInterface::getEarningsMedal);
 * types 0 and 1 look up the entry in gMedalsInfo[peak][type][entry] and return cBERewardInterface::getTrackMedal for
 * its track and kind. cFEStateTrophyRoom::updateBigArt, cFEStatePeakRoom::updateMedalsList and
 * cFEStateMountainRoom::updateMarkers read it.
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
INCLUDE_ASM("fe/festaterewards", __25cFEStateRewardGalleryBaseP9cUIEngineScii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Constructs the reward gallery base state for a player.
 *
 * Runs cUIState_cUIState, sets mHashName to 47 and installs cFEStateRewardGalleryBase_vtbl; stores mUserNum and its
 * controller mask (cFECustom::getPlayerCtrlMask) in mCtrlBits, mRewardType = @p rewardType, 4 rows by 8 columns
 * (mMaxRewardRows, mMaxRewardColumns) and mIconsFileIndex = -2, and clears the loading state, counts, highlighter
 * offsets, menu and text pointers and the 4 x 8 icon and icon-back tables. mCharID comes from new-player interface 1
 * (cBENewPlayerInterface::getPlayerCharID). With @p inStore set (opened in a store) mStoreNum follows the player's last
 * hub (cBENewPlayerInterface::getLastHub: 17-18 -> 1, 19-20 -> 2, 21 -> 3, else 1); otherwise it is -1. Then it calls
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

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
extern "C" void loadRewards__25cFEStateRewardGalleryBase(cFEStateRewardGalleryBase* self);
extern "C" void loadIcons__25cFEStateRewardGalleryBase(cFEStateRewardGalleryBase* self);
struct sRewardEntry_F0B0 {
    char name[8];
    int id;
};
struct sRewardGallery_F0B0 {
    char pad_0x0[0x7C];
    sRewardEntry_F0B0 entries[180];  // 0x7C
};

/**
 * Creates the reward gallery screen ("129 rewardgallery"), clears the 180 reward entries and starts loading.
 *
 * Calls cFEStateRewardGalleryBase::loadRewards() (checks whether the rewards are loaded, else starts the load) and, unless flag bit 3
 * of
 * +0x48 is set, cFEStateRewardGalleryBase::loadIcons().
 */
void cFEStateRewardGalleryBase::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("129 rewardgallery"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    int i;
    for (i = 0; i < 180; i++) {
        ((sRewardGallery_F0B0*)this)->entries[i].name[0] = 0;
        ((sRewardGallery_F0B0*)this)->entries[i].id = -1;
    }
    mNumIcons = 0;
    loadRewards();
    if (((mLoadingState >> 3) & 1) == 0) {
        loadIcons();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__25cFEStateRewardGalleryBaseP8cUIState);
#ifdef SKIP_ASM
/**
 * Prepares the reward gallery when it gains focus: measures the select bar's offset from the first grid cell and, once
 * the rewards and icons are loaded, highlights a cell.
 *
 * Vtable slot 6 of all six gallery vtables (the slot cFEStateCharEquip::onGainFocus fills in cFEStateCharEquip_vtbl).
 * With the first cell (+0x924) and the select bar (+0x8F8, "orange_select_bar") both bound, stores the bar's position
 * minus the cell's (cUIThing::getAbsPosition) in +0x70 (x) and +0x74 (y); cFEStateRewardGalleryBase::updateHighlither adds this offset back onto the highlighted
 * cell. Resets the first visible row (+0x64) to 0. When flags +0x48 have bit 3 (icons loaded) and bit 1 (rewards
 * loaded), the first cell becomes the current cell (+0x8FC) if none is set, then vtable slot 40 (cFEStateRewardGalleryBase::updateList)
 * refreshes the grid and slot 33 (cFEStateRewardGalleryBase::updateHelpText) shows the help text for reward 0.
 */
void cFEStateRewardGalleryBase::onGainFocus(cUIState*)
{
    t3Vector firstCellPos;
    t3Vector widgetPos;
    cUIThing* widget = (cUIThing*)(*(void**)&mpIcons[0]);
    if (widget != 0) {
        widget->getAbsPosition(&firstCellPos);
        widget = mpHilighter;
        if (widget != 0) {
            widget->getAbsPosition(&widgetPos);
            mVertHilighterOffset = widgetPos.y - firstCellPos.y;
            mHorizHilighterOffset = widgetPos.x - firstCellPos.x;
        }
    }
    mFirstVisibleRow = 0;
    int fl = mLoadingState;
    if (((fl >> 3) & 1) && ((fl >> 1) & 1)) {
        if ((int)mpSelected == 0) {
            mpSelected = (cUIIcon*)(*(int*)&mpIcons[0]);
        }
        updateList();
        updateHelpText(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
extern "C" void updateRewardsLoad__25cFEStateRewardGalleryBase(cFEStateRewardGalleryBase* self);
extern "C" void updateIconsLoad__25cFEStateRewardGalleryBase(cFEStateRewardGalleryBase* self);

/**
 * Runs the reward gallery's per-frame update: finishes the reward-list load, then the icon-file load, then the base
 * cUIState::onUpdate().
 *
 * Vtable slot 12 of the gallery vtables (cFEStateCharEquip::onUpdate's slot). Calls cFEStateRewardGalleryBase::updateRewardsLoad() and cFEStateRewardGalleryBase::updateIconsLoad().
 */
void cFEStateRewardGalleryBase::onUpdate()
{
    updateRewardsLoad();
    updateIconsLoad();
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onInputBegin__25cFEStateRewardGalleryBaseP8cUIInput);
#ifdef SKIP_ASM
struct cUIScreen;

// The engine's fallback UI sound interface (gp-relative).

static inline void Play_F270(cUISoundInterface* snd, int id)
{
    snd->playSound(id);
}

/**
 * Handles input on the reward gallery: back leaves it, accept views or buys the highlighted reward, and the direction
 * and page inputs move the highlight around the grid.
 *
 * Vtable slot 8 of the gallery vtables (cFEStateCharEquip::onInputBegin's slot). "Sound n" below is vtable slot 2 of
 * the engine's sound object (the word at mpEngine + 0x14), or of gUISoundNull when there is none; "test n" is vtable
 * slot n of @p in.
 * - Back (test 6): sound 3, hides all 32 grid cells (mpIcons, setVisible 0), plays the screen's "TransitionOut" frame,
 *   asks the engine's cFECustom (*mpEngine, its vtable slot 5: cFECustom_getPrevState) for the state to return to, passing 1
 *   when a store number is set (+0x8F0 >= 0), and pushes that with cUIStateStack::push().
 * - Accept (test 5): the reward index is first visible row (+0x64) * columns (+0x5C) + the current cell's mMiscData. An
 *   empty gallery (reward count +0x68 = 0) gets sound 4. An owned reward (slot 38, cFEStateRewardGalleryBase::isRewardOwned) opens with sound 6
 *   and slot 31 (cFEStateRewardGalleryBase::showReward), except cheat characters (type +0x4C = kRewardCheatChar), which
 *   get sound 4. An unowned one opens the buy popup (slot 32, cFEStateRewardGalleryBase::showBuyPopup) with sound 6
 *   only in a store (+0x8F0 >= 0) whose number equals the reward's store number (slot 36) when its cost (slot 35) is at
 *   most the cash (+0x54); otherwise sound 4.
 * - Tests 19/20 move the column left/right with wrap-around (right also wraps past the last reward); 17/18 move the row
 *   within the visible rows (+0x58), down wrapping once the row passes the total row count (+0x60); 27 and 25 move the
 *   first visible row back or forward by a page of rows, wrapping at either end.
 *
 * After a move the index is clamped to the last reward. If the cell or the page changed, stores the page, makes the
 * matching cell current (mpSelected), refreshes the grid (updateList) and the help text (slot 33) for the new index,
 * and plays sound 2 for up/down or sound 1 otherwise; if nothing changed it plays sound 4.
 *
 * @param in  the input object (its button tests)
 * @return true when the input was handled (every back, accept and move input)
 */
bool cFEStateRewardGalleryBase::onInputBegin(cUIInput* in)
{
    cUISoundInterface* snd = &gUISoundNull;
    if (mpEngine->mpSound != 0) {
        snd = mpEngine->mpSound;
    }
    if (in->isPrevious()) {
        Play_F270(snd, 3);
        int i;
        for (i = 0; i < 4; i++) {
            int j;
            for (j = 0; j < 8; j++) {
                cUIIcon* w = mpIcons[i][j];
                if (w != 0) {
                    w->setVisible(0);
                }
            }
        }
        mpScreen->playFrame(mpScreen->getFrameByLabel(GetHashValue32("TransitionOut")), 1);
        cUICustomInterface* mgr = mpEngine->mpCustom;
        void* backState = mgr->getPrevState((cUIState*)this, mStoreNum >= 0);
        mpEngine->mStateStack.push((cUIState*)backState);
        return true;
    }
    cUIIcon* cur = mpSelected;
    int curIdx = 0;
    if (((char*)cur) != 0) {
        curIdx = cur->mMiscData;
    }
    int changed = 0;
    int row = curIdx / mMaxRewardColumns;
    int col = curIdx % mMaxRewardColumns;
    int scroll = mFirstVisibleRow;
    if (in->isNext()) {
        int idx = mFirstVisibleRow * mMaxRewardColumns + curIdx;
        if (mNumTotalRewards > 0) {
            if (isRewardOwned(idx)) {
                if (mRewardType != kRewardCheatChar) {
                    Play_F270(snd, 6);
                    showReward(idx);
                } else {
                    Play_F270(snd, 4);
                }
            } else {
                if (mStoreNum >= 0) {
                    const void* item = getReward(idx);
                    int kind = mStoreNum;
                    if (kind == getRewardStoreNum(item) && getRewardCost(item) <= mMoney) {
                        Play_F270(snd, 6);
                        showBuyPopup(idx);
                    } else {
                        Play_F270(snd, 4);
                    }
                } else {
                    Play_F270(snd, 4);
                }
            }
            return true;
        }
        Play_F270(snd, 4);
        return true;
    } else {
        if (in->isLeft()) {
            col--;
            if (col < 0) col = mMaxRewardColumns - 1;
            changed = 1;
        } else if (in->isRight()) {
            col++;
            if (col >= mMaxRewardColumns || (mFirstVisibleRow + row) * mMaxRewardColumns + col >= mNumTotalRewards) col = 0;
            changed = 1;
        } else if (in->isUp()) {
            row--;
            if (row < 0) row = mMaxRewardRows - 1;
            changed = 1;
        } else if (in->isDown()) {
            row++;
            if (row >= mMaxRewardRows || mNumRows < mFirstVisibleRow + row) row = 0;
            changed = 1;
        } else if (in->isLShift1()) {
            scroll -= mMaxRewardRows;
            if (scroll < 0) scroll = (mNumRows - 1) / mMaxRewardRows * mMaxRewardRows;
            changed = 1;
        } else if (in->isRShift1()) {
            changed = 1;
            scroll += mMaxRewardRows;
            if (scroll >= mNumRows) scroll = 0;
        }
        if (changed) {
        int cols = mMaxRewardColumns;
        int local = row * cols + col;
        int idx = local + scroll * cols;
        if (idx >= mNumTotalRewards) idx = mNumTotalRewards - 1;
        local = idx - scroll * cols;
        if (curIdx != local || scroll != mFirstVisibleRow) {
            mFirstVisibleRow = scroll;
            mpSelected = mpIcons[local / cols][local % cols];
            updateList();
            updateHelpText(idx);
            if (in->isUp() || in->isDown()) {
                Play_F270(snd, 2);
            } else {
                Play_F270(snd, 1);
            }
            return true;
        }
        Play_F270(snd, 4);
        return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__25cFEStateRewardGalleryBaseP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline void show_F820(cUIThing* w, int on)
{
    w->setVisible(on);
}

/**
 * Binds the reward gallery's widgets by name as the screen creates them, and fills the fixed ones.
 *
 * Stores the help text, arrows, select bar, counters ("max_rewards", "num_rewards" as %d), page text, reward
 * name,
 * cost and cash widgets; sets the title, the "reward name colon" label and the poster icon for the gallery's
 * reward
 * type (3 posters, 4 trading cards, 5 art, 6 videos, 7 toys, 8 cheat characters); and records the grid cells.
 *
 * @param w  the widget being created
 */
void cFEStateRewardGalleryBase::onWidgetCreate(cUIThing* w)
{
    char buf[16];
    int hash = w->mHashName;

    if (hash == GetHashValue32("helptext")) {
        mpHelpText = (cUIText*)w;
        show_F820(w, 0);
    } else if (hash == GetHashValue32("arrow_up")) {
        mpArrowUp = (cUIIcon*)w;
    } else if (hash == GetHashValue32("arrow_down")) {
        mpArrowDown = (cUIIcon*)w;
    } else if (hash == GetHashValue32("orange select bar")) {
        mpHilighter = w;
        show_F820(w, 0);
    } else if (hash == GetHashValue32("max_rewards")) {
        mpTotalRewards = (cUIText*)w;
        sprintf(buf, "%d", mNumTotalRewards);
        mpTotalRewards->setAsciiString(buf);
    } else if (hash == GetHashValue32("num_rewards")) {
        mpNumRewards = (cUIText*)w;
        sprintf(buf, "%d", mNumUnlockedRewards);
        mpNumRewards->setAsciiString(buf);
    } else if (hash == GetHashValue32("slash")) {
        ((cUIText*)w)->setAsciiString("/");
    } else if (hash == GetHashValue32("Menu0000")) {
        mpMenu = w;
    } else if (hash == GetHashValue32("Poster icon")) {
        switch (mRewardType) {
        case kRewardPoster:
            {
                cUIEngine* ui = mpEngine;
                int texHash = GetHashValue32("poster icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(texHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardCard:
            {
                cUIEngine* ui = mpEngine;
                int texHash = GetHashValue32("trading card icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(texHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardArt:
            {
                cUIEngine* ui = mpEngine;
                int texHash = GetHashValue32("art icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(texHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardVideo:
            {
                cUIEngine* ui = mpEngine;
                int texHash = GetHashValue32("video icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(texHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardToy:
            {
                cUIEngine* ui = mpEngine;
                int texHash = GetHashValue32("toys icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(texHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        }
    } else if (hash == GetHashValue32("screentitle")) {
        switch (mRewardType) {
        case kRewardPoster:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPosters"));
            break;
        case kRewardCard:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTradeCard"));
            break;
        case kRewardArt:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNArt"));
            break;
        case kRewardVideo:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNVideos"));
            break;
        case kRewardToy:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNToys"));
            break;
        case kRewardCheatChar:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_TITLECheatCharacter"));
            break;
        }
    } else if (hash == GetHashValue32("Page of text")) {
        mpPageNumberText = (cUIText*)w;
        ((cUIText*)w)->setAsciiString("");
    } else if (hash == GetHashValue32("reward name colon")) {
        int type = mRewardType;
        if (type == kRewardPoster)
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPosterColon"));
        else if (type == kRewardCard)
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCardColon"));
        else if (type == kRewardArt)
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNArtColon"));
        else if (type == kRewardVideo)
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNVideoColon"));
        else if (type == kRewardToy)
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNToyColon"));
        else if (type == kRewardCheatChar)
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCheatCharColon"));
    } else if (hash == GetHashValue32("reward name")) {
        mpRewardNameText = (cUIText*)w;
        ((cUIText*)w)->setAsciiString("");
    } else if (hash == GetHashValue32("reward cost")) {
        mpRewardCostText = (cUIText*)w;
        ((cUIText*)w)->setAsciiString("");
    } else if (hash == GetHashValue32("you have amount")) {
        mpAvailableCashText = (cUIText*)w;
        updateAvailableCash();
    } else {
        for (int row = 0; row < mMaxRewardRows; row++) {
            for (int col = 0; col < mMaxRewardColumns; col++) {
                if (hash == GetHashValue32(cFEStateRewardGalleryBase::iconWidgetNameTable[row][col])) {
                    w->mMiscData = row * mMaxRewardColumns + col;
                    show_F820(w, 0);
                    mpIcons[row][col] = (cUIIcon*)w;
                } else if (hash == GetHashValue32(cFEStateRewardGalleryBase::iconBackWidgetNameTable[row][col])) {
                    mpIconBacks[row][col] = w;
                    show_F820(w, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onPopupEvent__25cFEStateRewardGalleryBaseP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Tracks popups over the reward gallery and buys the highlighted reward when the buy popup is accepted.
 *
 * Vtable slot 17 of the gallery vtables (cFEStateCharEquip::onPopupEvent's slot). kONPOPUPCREATE: unless the popup's
 * mHashName is cUIStateBuyPopup::kStateID, clears the mVisible bit (bit 3) of the gallery's mAttrState.
 * kONPOPUPDESTROY: sets mVisible again and, when the popup is the buy popup (mHashName 7) with mbAccept set, calls
 * vtable slot 30 (cFEStateRewardGalleryBase::buyReward) for the highlighted reward (first visible row +0x64 * columns
 * +0x5C + the current cell's mMiscData). Other events are ignored.
 *
 * @param widget  the popup state that sent the event (a cUIStateBuyPopup when its mHashName is 7)
 * @param msg     the popup event; kONPOPUPCREATE and kONPOPUPDESTROY are handled
 */
void cFEStateRewardGalleryBase::onPopupEvent(cUIState* widget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPOPUPCREATE:
        if (widget->mHashName != cUIStateBuyPopup::kStateID) {
            mAttrState &= ~8;
        }
        break;
    case cUIState::kONPOPUPDESTROY:
        if (((mAttrState >> 3) & 1) == 0) {
            mAttrState |= 8;
        }
        if (widget->mHashName == cUIStateBuyPopup::kStateID && ((cUIStateBuyPopup*)widget)->mbAccept != 0) {
            buyReward(mFirstVisibleRow * mMaxRewardColumns + mpSelected->mMiscData);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", cFEStateRewardGalleryBase_getIconID);
#ifdef SKIP_ASM
/**
 * Returns the GrMan handle of the gallery icon with the given name, or -1.
 *
 * Searches the icon table built by allocIcons (mNumIcons entries of mIcons: the name and the handle) with strcmp. The
 * per-gallery icon lookups (cFEStateRewardGalleryPosters::getIconID and its copies) call it with the first 4
 * characters of a reward's icon name.
 *
 * @param name  the icon name (4 characters, NUL-terminated)
 * @return the icon's handle, or -1 when no entry has that name
 */
int cFEStateRewardGalleryBase::getIconID(const char* name)
{
    int i;
    for (i = 0; i < mNumIcons; i++) {
        if (strcmp(mIcons[i].mName, name) == 0) {
            return mIcons[i].mID;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadIcons__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Starts loading the gallery's icon file, or marks the icons loaded when the gallery has none.
 *
 * The file name comes from vtable slot 25 (the per-gallery icon file, e.g. cFEStateRewardGalleryPosters::getIconsFileName's
 * "data/char/rwrdps2.big|poster_icon.ssh"; the cheat-character gallery has none). With a name, cFEBoltFileManager_requestFile() requests
 * it from the FE file table (SSXApp->RealFE + 0x1A70) in the bank of the player's character (+0x50) with arguments 9, 1
 * and 0, the slot goes into +0x8EC, and flags +0x48 get bit 2 (icons loading) set and bit 3 (icons loaded) cleared;
 * otherwise bit 3 is set and bit 2 cleared. Slot 25 is called twice, once to test and once for the name. Called by
 * cFEStateRewardGalleryBase::onCreateScreen while bit 3 is clear.
 */
void cFEStateRewardGalleryBase::loadIcons()
{
    char* mgr = SSXApp->RealFE->mBoltFileManager;
    if (getIconsFileName() != 0) {
        mIconsFileIndex = cFEBoltFileManager_requestFile(mgr, mCharID, (void*)getIconsFileName(), 9, 1, 0);
        mLoadingState = (mLoadingState & ~8) | 4;
    } else {
        mLoadingState = (mLoadingState | 8) & ~4;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateIconsLoad__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
struct sSelf001CFFF8;
extern "C" void allocIcons__25cFEStateRewardGalleryBaseP9SHAPEFILE(cFEStateRewardGalleryBase* self, SHAPEFILE* data);

/**
 * Finishes the icon-file load: once the file is in, builds the icon table from it and releases the file.
 *
 * Only while bit 3 (icons loaded) of flags +0x48 is clear, and once cFEBoltFileManager::isFileLoaded() reports the slot in +0x8EC (bank
 * +0x50 of the FE file table, SSXApp->RealFE + 0x1A70) ready: passes the file from cFEBoltFileManager::getFileDataValue() to cFEStateRewardGalleryBase::allocIcons(),
 * releases the slot (cFEBoltFileManager::releaseFile), sets +0x8EC to -1, clears bit 2 and sets bit 3. If the rewards are loaded too (bit
 * 1), the first cell (+0x924) becomes the current cell (+0x8FC) and vtable slots 40 (cFEStateRewardGalleryBase::updateList, grid refresh) and
 * 33 (cFEStateRewardGalleryBase::updateHelpText, reward 0) run.
 */
void cFEStateRewardGalleryBase::updateIconsLoad()
{
    if (((mLoadingState >> 3) & 1) == 0) {
        cFEBoltFileManager* mgr = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
        if (mgr->isFileLoaded(mCharID, mIconsFileIndex) != 0) {
            allocIcons((SHAPEFILE*)mgr->getFileDataValue(mCharID, mIconsFileIndex));
            mgr->releaseFile(mCharID, mIconsFileIndex);
            mIconsFileIndex = -1;
            mLoadingState = (mLoadingState & ~4) | 8;
            if ((mLoadingState >> 1) & 1) {
                mpSelected = (cUIIcon*)(*(int*)&mpIcons[0]);
                updateList();
                updateHelpText(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocIcons__25cFEStateRewardGalleryBaseP9SHAPEFILE);
#ifdef SKIP_ASM
extern "C" void SHAPE_name(void* data, int i, void* entry);
struct sDataEnt001CFFF8 {
    int off;
    int f4;
};
struct sSelf001CFFF8 {
    char pad[0x78];
    int count;
    tIconInfo entries[1];
};

/**
 * Builds the gallery's icon table from a loaded icon file (an SSH shape file), registering each shape with GrMan.
 *
 * With @p data 0 the table is emptied (count +0x78 = 0). Otherwise the count is the file's shape count (its word at
 * +8); for each shape SHAPE_name() copies the 4-character name into the 12-byte entry at +0x7C (terminated at the fifth
 * byte) and GrMan's virtual v46 (as the view declares it) registers the shape header (data + the shape's offset) with
 * the entry, 0, 1 and -1; its result becomes the entry's handle. There is no check against the 180 entries the table
 * holds.
 *
 * @param data  the loaded icon file, or 0
 */
void cFEStateRewardGalleryBase::allocIcons(SHAPEFILE* data)
{
    if (data == 0) {
        mNumIcons = 0;
        return;
    }
    mNumIcons = data->num;
    int i;
    for (i = 0; i < mNumIcons; i++) {
        SHAPE_name(data, i, &mIcons[i]);
        mIcons[i].mName[4] = 0;
        // ORIGINAL-PTR: a shape file's table holds each shape's byte offset from the start of the file (a file blob)
        const SHAPE* shape = (const SHAPE*)((char*)data + data->tbl[i].offset);
        mIcons[i].mID = GrMan->AddTexture(shape, mIcons[i].mName, 0, 1, -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeIcons__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Empties the gallery's icon table, releasing every registered icon and any icon-file slot still held.
 *
 * Each entry with a handle >= 0 is released through GrMan's virtual v50 (as the view declares it); every entry's handle
 * becomes -1 and its name empty. A file slot in +0x8EC that is >= 0 is released in the FE file table (cFEBoltFileManager::releaseFile,
 * bank +0x50) and set to -1. Clears bit 3 (icons loaded) of flags +0x48. The callers are in fe/fepopupmisc.cpp, among
 * them the gallery vtables' slot-1 destructors (cFEStateRewardGalleryConceptArts__cFEStateRewardGalleryConceptArts, cFEStateRewardGalleryVideos__cFEStateRewardGalleryVideos, cFEStateRewardGalleryToys__cFEStateRewardGalleryToys, cFEStateRewardGalleryCheatChars__cFEStateRewardGalleryCheatChars).
 */
void cFEStateRewardGalleryBase::purgeIcons()
{
    int i;
    for (i = 0; i < mNumIcons; i++) {
        if (mIcons[i].mID >= 0) {
            GrMan->RemoveTexture(mIcons[i].mID);
        }
        mIcons[i].mID = -1;
        mIcons[i].mName[0] = 0;
    }
    int iconSlot = mIconsFileIndex;
    if (iconSlot >= 0) {
        ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->releaseFile(mCharID, iconSlot);
        mIconsFileIndex = -1;
    }
    mLoadingState &= ~8;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadRewards__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Starts loading the reward list, or builds it at once when the reward database is ready.
 *
 * Uses the reward interface (cBE_getInterface__Fv kind 13). When cBERewardInterface::isRewardsLoaded() reports the database not ready, sets
 * bit 0 (rewards loading) of flags +0x48, clears bit 1 and starts it with cBERewardInterface::loadRewards() (cBERewardDB::init). Otherwise
 * sets bit 1 (rewards loaded), clears bit 0, fills the gallery's list through vtable slot 28 (the per-gallery list
 * builder, e.g. cFEStateRewardGalleryPosters::allocRewards) and sets the total row count +0x60 to the reward count (+0x68) divided by the columns
 * (+0x5C), rounded up. Called by cFEStateRewardGalleryBase::onCreateScreen.
 */
void cFEStateRewardGalleryBase::loadRewards()
{
    cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    if (iface->isRewardsLoaded() == 0) {
        mLoadingState = (mLoadingState & ~2) | 1;
        iface->loadRewards();
    } else {
        mLoadingState = (mLoadingState & ~1) | 2;
        allocRewards();
        mNumRows = (mNumTotalRewards + mMaxRewardColumns - 1) / mMaxRewardColumns;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateRewardsLoad__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Finishes the reward-list load once the reward database is ready, and highlights the first cell when the icons are in
 * too.
 *
 * Only while bit 1 (rewards loaded) of flags +0x48 is clear and cBERewardInterface::isRewardsLoaded() reports the database (reward interface,
 * kind 13) ready: sets bit 1, clears bit 0, builds the list (vtable slot 28) and sets the total row count +0x60 to the
 * reward count (+0x68) divided by the columns (+0x5C), rounded up. When the icons are loaded (bit 3), the first cell
 * (+0x924) becomes the current cell (+0x8FC) and slots 40 (cFEStateRewardGalleryBase::updateList) and 33
 * (cFEStateRewardGalleryBase::updateHelpText, reward 0) run.
 */
void cFEStateRewardGalleryBase::updateRewardsLoad()
{
    if (((mLoadingState >> 1) & 1) == 0) {
        if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->isRewardsLoaded() != 0) {
            mLoadingState = (mLoadingState & ~1) | 2;
            allocRewards();
            mNumRows = (mNumTotalRewards + mMaxRewardColumns - 1) / mMaxRewardColumns;
            if ((mLoadingState >> 3) & 1) {
                mpSelected = (cUIIcon*)(*(int*)&mpIcons[0]);
                updateList();
                updateHelpText(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", buyReward__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
/**
 * Gives the player a reward bought in the gallery, then refreshes the cash and the reward display.
 *
 * Vtable slot 30 of the gallery vtables; cFEStateRewardGalleryBase::onPopupEvent calls it when the buy popup is accepted. Calls cBERewardInterface::buyReward()
 * on the reward interface (kind 13) with mUserNum, the character (+0x50), the gallery's reward type (+0x4C), @p
 * rewardIndex and 1; reads the cash back into +0x54 with cBEEconInterface_getMoney() (interface kind 11); then runs
 * vtable slots 42 (cFEStateRewardGalleryBase::updateRewardInfo, name and cost), 33 (cFEStateRewardGalleryBase::updateHelpText for @p rewardIndex), 43
 * (cFEStateRewardGalleryBase::updateAvailableCash, cash) and 45 (cFEStateRewardGalleryBase::updateHighlither,
 * highlight).
 *
 * @param rewardIndex  index of the reward in the gallery's list
 */
void cFEStateRewardGalleryBase::buyReward(int rewardIndex)
{
    ((cBERewardInterface*)cBE::getBE()->getInterface(13))->buyReward(mUserNum, mCharID, mRewardType, rewardIndex, 1);
    mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, mCharID);
    updateRewardInfo();
    updateHelpText(rewardIndex);
    updateAvailableCash();
    updateHighlither();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", showReward__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
extern "C" void* __21cFEStatePreviewRewardP9cUIEngineP8cUIStateSc(cFEStatePreviewReward* self, cUIEngine* engine, cUIState* owner, int player);
extern "C" void setReward__21cFEStatePreviewRewardiPv(cFEStatePreviewReward* self, int kind, void* data);
extern "C" void* __19cFEStateVideoPlayerP9cUIEngineP8cUIStateSc(cFEStateVideoPlayer* self, cUIEngine* engine, cUIState* owner, signed char idx);
extern "C" void setVideoSourceFiles__19cFEStateVideoPlayerPCcT1(cFEStateVideoPlayer* self, const char* a, const char* b);


/**
 * Opens the viewer for the selected reward as a popup: a preview for posters, cards, art and toys, a video
 * player for videos.
 *
 * The reward comes from getReward (vtable slot 34). Types 3, 4, 5 and 7 push a cFEStatePreviewReward; type 6 pushes a
 * cFEStateVideoPlayer playing the reward's file. Other types show nothing.
 *
 * @param rIndex  the reward index
 */
void cFEStateRewardGalleryBase::showReward(int rIndex)
{
    void* nextState = 0;
    tVideoInfo* data = (tVideoInfo*)getReward(rIndex);
    switch (mRewardType) {
    case kRewardPoster:
    case kRewardCard:
    case kRewardArt:
    case kRewardToy:
        nextState = new ("cFEStatePreviewReward", 0, 0) cFEStatePreviewReward(mpEngine, (cUIState*)this, mUserNum);
        ((cFEStatePreviewReward*)nextState)->setReward(mRewardType, data);
        break;
    case kRewardVideo:
        nextState = new ("cFEStateVideoPlayer", 0, 0) cFEStateVideoPlayer(mpEngine, (cUIState*)this, mUserNum);
        ((cFEStateVideoPlayer*)nextState)->setVideoSourceFiles(((const tVideoInfo*)data)->mpVideoFileName, 0);
        break;
    }
    if (nextState != 0) {
        mpEngine->mStateStack.pushPopup((cUIState*)nextState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", showBuyPopup__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
void cBuyPopupInfo_initBuyReward_view(void* self, int type, const char* name, int cost,
                                      int money) __asm__("initBuyReward__13cBuyPopupInfoiPCcii");

/**
 * Opens the buy popup for a reward: a 0x70-byte cUIStateBuyPopup holding the reward's name and cost and the player's
 * cash.
 *
 * Vtable slot 32 of the gallery vtables; cFEStateRewardGalleryBase::onInputBegin calls it with the reward index. The
 * reward comes from getReward (slot 34, the per-gallery reward getter). The popup is built by
 * cUIStateBuyPopup::cUIStateBuyPopup() (the engine, this gallery as parent, mUserNum);
 * initBuyReward__13cBuyPopupInfoiPCcii() fills its mInfo (+0x48) with the reward type (+0x4C), the reward's name (slot 37), its cost (slot 35)
 * and the cash (+0x54); cUIStateStack::pushPopup() pushes it on the engine's state stack (mpEngine + 0x18).
 *
 * @param rIndex  the reward index
 */
void cFEStateRewardGalleryBase::showBuyPopup(int rIndex)
{
    const void* reward = getReward(rIndex);
    char* popup = (char*)new ("cUIStateBuyPopup", 0, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
    const char* rewardName = getRewardName(reward);
    int cost = getRewardCost(reward);
    cBuyPopupInfo_initBuyReward_view(popup + 0x48, mRewardType, rewardName, cost, mMoney);
    mpEngine->mStateStack.pushPopup((cUIState*)popup);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", isRewardOwned__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
extern "C" bool isRewardOwned1__18cBERewardInterfaceiiii(void* iface, int a, int b, int c, int d);

/**
 * Tests whether the player owns a reward of the gallery.
 *
 * Vtable slot 38 of the gallery vtables. Returns cBERewardInterface::isRewardOwned1() on the reward interface (kind 13)
 * for mUserNum, the character (+0x50), the reward type (+0x4C) and @p rewardIndex; the slot's callers
 * (cFEStateRewardGalleryBase::onInputBegin, cFEStateRewardGalleryBase::updateRewardInfo,
 * cFEStateRewardGalleryBase::updateHighlither) test it.
 *
 * @param rewardIndex  index of the reward in the gallery's list
 * @return true if the reward is owned
 */
bool cFEStateRewardGalleryBase::isRewardOwned(int rewardIndex)
{
    return isRewardOwned1__18cBERewardInterfaceiiii(cBE::getBE()->getInterface(13), mUserNum,
                                             mCharID, mRewardType, rewardIndex);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateHelpText__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
struct cUIText;

static inline void setHelp_0648(char* self, char* key)
{
    (*(cUIText**)(self + 0x900))->setUnicodeStringByID(GetHashValue32(key));
}

/**
 * Shows the help line for a reward: view or select it if owned, else where it can be bought and whether cash
 * suffices.
 *
 * Owned rewards show kT_129HELPViewItem (cheat characters: kT_129HELPSelectCheatChar). Otherwise, outside a
 * store
 * (+0x8F0 < 0) it says buy in CTM; in another peak's store, buy in peak 1-3; in its own store, buy or save
 * cash
 * (cash at +0x54 against the cost). A cheat character with no store number shows the reward's own text.
 *
 * @param idx  reward index (On Tour rIndex)
 */
// PORT: item pointers passed through int vtable parameters.
void cFEStateRewardGalleryBase::updateHelpText(int idx)
{
    cUIThing* txt = mpHelpText;
    if (txt == 0)
        return;
    txt->setVisible(0);
    tCheatCharInfo* item = (tCheatCharInfo*)getReward(idx);
    if (((char*)item) == 0)
        return;
    int state = getRewardStoreNum((const void*)item);
    mpHelpText->setVisible(1);
    if (mRewardType == kRewardCheatChar) {
        if (isRewardOwned(idx)) {
            setHelp_0648(((char*)this), "kT_129HELPSelectCheatChar");
        } else if (state < 0) {
            setHelp_0648(((char*)this), ((const tCheatCharInfo*)item)->mpHelpStringID);
        } else {
            int selected = mStoreNum;
            if (selected >= 0) {
                if (state != selected) {
                    if (state == 1)
                        setHelp_0648(((char*)this), "kT_129HELPBuyInPeak1");
                    else if (state == 2)
                        setHelp_0648(((char*)this), "kT_129HELPBuyInPeak2");
                    else
                        setHelp_0648(((char*)this), "kT_129HELPBuyInPeak3");
                } else {
                    if (mMoney < getRewardCost((const void*)item))
                        setHelp_0648(((char*)this), "kT_129HELPSaveCashItem");
                    else
                        setHelp_0648(((char*)this), "kT_129HELPBuyItem");
                }
            } else {
                setHelp_0648(((char*)this), "kT_129HELPBuyInCTM");
            }
        }
    } else {
        if (isRewardOwned(idx)) {
            setHelp_0648(((char*)this), "kT_129HELPViewItem");
        } else {
            int selected = mStoreNum;
            if (selected >= 0) {
                if (state != selected) {
                    if (state == 1)
                        setHelp_0648(((char*)this), "kT_129HELPBuyInPeak1");
                    else if (state == 2)
                        setHelp_0648(((char*)this), "kT_129HELPBuyInPeak2");
                    else
                        setHelp_0648(((char*)this), "kT_129HELPBuyInPeak3");
                } else {
                    if (mMoney < getRewardCost((const void*)item))
                        setHelp_0648(((char*)this), "kT_129HELPSaveCashItem");
                    else
                        setHelp_0648(((char*)this), "kT_129HELPBuyItem");
                }
            } else {
                setHelp_0648(((char*)this), "kT_129HELPBuyInCTM");
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateRow__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
static inline void show_08A0(cUIIcon* c, int on)
{
    c->setVisible(on);
}

/**
 * Refreshes one row of the reward grid: owned rewards show their icon, others a dollar sign or a question
 * mark.
 *
 * The dollar sign marks rewards sold in the current store. Cells past the last reward are hidden.
 *
 * @param row  grid row on screen (On Tour rowNum)
 */
void cFEStateRewardGalleryBase::updateRow(int row)
{
    int idx = (mFirstVisibleRow + row) * mMaxRewardColumns;
    for (int col = 0; col < mMaxRewardColumns; col++, idx++) {
        if (idx < mNumTotalRewards) {
            show_08A0(mpIcons[row][col], 1);
            mpIconBacks[row][col]->setVisible(1);
            if (isRewardOwned(idx) != 0) {
                int rewardIndex = getIconID(idx);
                if (rewardIndex >= 0) {
                    cUIIcon* cell = mpIcons[row][col];
                    cell->mTextureID = rewardIndex;
                    cell->mpTextureElem = 0;
                } else {
                    int texture = (int)getTextureElement(idx);
                    if (texture != 0) {
                        cUIIcon* cell = mpIcons[row][col];
                        cell->mpTextureElem = (const cTextureElement*)((void*)texture);
                        cell->mTextureID = -1;
                    }
                }
            } else {
                int rewardItem = (int)getReward(idx);
                void* icon;
                if (mStoreNum >= 0 && getRewardStoreNum((const void*)rewardItem) == mStoreNum) {
                    cUIEngine* ui = mpEngine;
                    int iconHash = GetHashValue32("dollar sign");
                    icon = ui->mTextureBank.getElementByHashname(iconHash);
                } else {
                    cUIEngine* ui = mpEngine;
                    int iconHash = GetHashValue32("questmark");
                    icon = ui->mTextureBank.getElementByHashname(iconHash);
                }
                cUIIcon* cell = mpIcons[row][col];
                cell->mpTextureElem = (const cTextureElement*)icon;
                cell->mTextureID = -1;
            }
            cUIIcon* cell = mpIcons[row][col];
            cell->setColour(*(const tARGB*)gFadedColour);
        } else {
            show_08A0(mpIcons[row][col], 0);
            mpIconBacks[row][col]->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateList__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Refreshes the whole reward grid: every visible row, then the arrows, highlight, counters, page number and reward
 * info.
 *
 * Calls vtable slot 39 (cFEStateRewardGalleryBase::updateRow) for each of the +0x58 rows, then slots 46 (cFEStateRewardGalleryBase::updateArrows),
 * 45 (cFEStateRewardGalleryBase::updateHighlither), 44 (cFEStateRewardGalleryBase::updateCounter), 41 (cFEStateRewardGalleryBase::updatePageNumber) and 42 (cFEStateRewardGalleryBase::updateRewardInfo).
 */
void cFEStateRewardGalleryBase::updateList()
{
    int i;
    for (i = 0; i < mMaxRewardRows; i++) {
        updateRow(i);
    }
    updateArrows();
    updateHighlither();
    updateCounter();
    updatePageNumber();
    updateRewardInfo();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updatePageNumber__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);


/**
 * Updates the "page X of Y" text and shows the L1/R1 page buttons only when there is more than one page.
 *
 * Clears the text when the localized format kT_OVRCMNPageOf is missing.
 */
void cFEStateRewardGalleryBase::updatePageNumber()
{
    if (mpPageNumberText == 0)
        return;
    cUILocaleInterface* locale = mpScreen->mpState->mpEngine->mpLocaleInterface;
    if (locale != 0) {
        unsigned short* fmt = locale->getStringByHash(GetHashValue32("kT_OVRCMNPageOf"));
        if (fmt != 0) {
            unsigned short buf[100];
            int per = mMaxRewardRows;
            int pages = (mNumRows + per - 1) / per;
            sprintf1(buf, fmt, (mFirstVisibleRow + per - 1) / per + 1, pages);
            mpPageNumberText->setUnicodeString(buf);
            cUIThing* buttonPrompt = mpScreen->getObjectByHashName(GetHashValue32("R1_ps2"));
            if (buttonPrompt != 0) {
                buttonPrompt->setVisible(pages > 1);
            }
            buttonPrompt = mpScreen->getObjectByHashName(GetHashValue32("L1_ps2"));
            if (buttonPrompt != 0) {
                buttonPrompt->setVisible(pages > 1);
            }
            return;
        }
    }
    mpPageNumberText->setAsciiString("");
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateRewardInfo__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Shows the highlighted reward's name and, while it is unowned and has a price, its cost.
 *
 * With no current cell (+0x8FC) both texts, "reward_name" (+0x908) and "reward_cost" (+0x90C), are emptied. Otherwise
 * the reward at first visible row (+0x64) * columns (+0x5C) + the cell's mMiscData comes from vtable slot 34; its name
 * (slot 37) goes into reward_name, and reward_cost shows getDollarString() of its cost (slot 35) when that is above 0
 * and the reward is not owned (slot 38), else an empty string. Missing text widgets are skipped.
 */
void cFEStateRewardGalleryBase::updateRewardInfo()
{
    cUIIcon* grid = mpSelected;
    if (((char*)grid) == 0) {
        if (mpRewardNameText != 0)
            mpRewardNameText->setAsciiString("");
        if (mpRewardCostText != 0)
            mpRewardCostText->setAsciiString("");
        return;
    }
    int idx = mFirstVisibleRow * mMaxRewardColumns + grid->mMiscData;
    void* item = (void*)getReward(idx);
    if (mpRewardNameText != 0) {
        mpRewardNameText->setAsciiString(getRewardName(item));
    }
    if (mpRewardCostText != 0) {
        int price = getRewardCost(item);
        if (price > 0) {
            if (isRewardOwned(idx) == 0) {
                mpRewardCostText->setAsciiString(getDollarString(price));
                return;
            }
        }
        mpRewardCostText->setAsciiString("");
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateAvailableCash__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Shows the player's cash (+0x54) as a dollar string in the "you_have_amount" text (+0x910), when that widget exists.
 */
void cFEStateRewardGalleryBase::updateAvailableCash()
{
    if (mpAvailableCashText != 0) {
        mpAvailableCashText->setAsciiString(getDollarString(mMoney));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateCounter__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Writes the two reward counters as "%d": "max_rewards" (+0x918) gets the word at +0x6C and "num_rewards" (+0x914) the
 * reward count +0x68.
 *
 * A missing widget is skipped. Likely bug: cFEStateRewardGalleryBase::onWidgetCreate fills the same widgets the other
 * way round (max_rewards from +0x68, num_rewards from +0x6C), so one of the two has the pair swapped.
 */
void cFEStateRewardGalleryBase::updateCounter()
{
    char buf[32];
    if (mpTotalRewards != 0) {
        sprintf(buf, "%d", mNumUnlockedRewards);
        mpTotalRewards->setAsciiString(buf);
    }
    if (mpNumRewards != 0) {
        sprintf(buf, "%d", mNumTotalRewards);
        mpNumRewards->setAsciiString(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateHighlither__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Moves the select bar onto the highlighted cell and gives that cell the reward's icon when the reward is owned.
 *
 * With a select bar (+0x8F8): when there is a current cell (+0x8FC), the bar's mPosition becomes the cell's position
 * plus the offset in +0x70/+0x74 (keeping the bar's own z) and the bar is shown; otherwise it is hidden. Then, with a
 * current cell, for the reward at first visible row (+0x64) * columns (+0x5C) + the cell's mMiscData: when it is owned
 * (vtable slot 38), the cell's mTextureID becomes the icon id from slot 26 (the per-gallery icon lookup) with
 * mpTextureElem 0, or, when that id is negative, mTextureID -1 and mpTextureElem from slot 27 (the texture-element
 * lookup the cheat-character gallery fills in). Finally sets the cell's colour (setColour) to gSolidColour.
 */
void cFEStateRewardGalleryBase::updateHighlither()
{
    cUIThing* icon = mpHilighter;
    if (((char*)icon) != 0) {
        if ((char*)mpSelected != 0) {
            t3Vector cellPos;
            t3Vector barPos;
            mpSelected->getAbsPosition(&cellPos);
            mpHilighter->getAbsPosition(&barPos);
            barPos.y = cellPos.y + mVertHilighterOffset;
            barPos.x = cellPos.x + mHorizHilighterOffset;
            *(&mpHilighter->mPosition) = barPos;
            cUIThing* selectBar = mpHilighter;
            selectBar->setVisible(1);
        } else {
            icon->setVisible(0);
        }
    }
    cUIIcon* grid = mpSelected;
    if (((char*)grid) == 0)
        return;
    int idx = mFirstVisibleRow * mMaxRewardColumns + grid->mMiscData;
    if (isRewardOwned(idx) != 0) {
        int iconId = getIconID(idx);
        if (iconId < 0) {
            int textureElement = (int)getTextureElement(idx);
            cUIIcon* curCell = mpSelected;
            curCell->mTextureID = -1;
            curCell->mpTextureElem = (const cTextureElement*)textureElement;
        } else {
            cUIIcon* curCell = mpSelected;
            curCell->mTextureID = iconId;
            curCell->mpTextureElem = 0;
        }
    }
    cUIIcon* curCell = mpSelected;
    curCell->setColour(*(const tARGB*)gSolidColour);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateArrows__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
/**
 * Shows the up arrow (+0x91C) when the first visible row (+0x64) is past 0, and the down arrow (+0x920) when more rows
 * (+0x60) follow the visible ones (+0x58).
 */
void cFEStateRewardGalleryBase::updateArrows()
{
    cUIIcon* obj = mpArrowUp;
    if (obj != 0) {
        obj->setVisible(mFirstVisibleRow > 0);
    }
    cUIIcon* obj2 = mpArrowDown;
    if (obj2 != 0) {
        obj2->setVisible(mFirstVisibleRow + mMaxRewardRows < mNumRows);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __28cFEStateRewardGalleryPostersP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the posters reward gallery (reward type kRewardPoster), which cFECustom_getNextState allocates (2772
 * bytes) under the tag "cFEStateRewardGalleryPosters".
 *
 * Runs the gallery base constructor cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() with type kRewardPoster,
 * installs vtable cFEStateRewardGalleryPosters_vtbl and clears the reward count (+0x68), the list base (+0xA24) and the
 * 43 list entries from +0xA28.
 *
 * @param engine  the UI engine
 * @param idx     user number
 * @param inStore      nonzero when opened from the lodge (cFECustom_getNextState passes gInLodge); cFEStateRewardGalleryBase::cFEStateRewardGalleryBase then sets
 *                the store number (+0x8F0) from the player's last hub
 */
cFEStateRewardGalleryPosters::cFEStateRewardGalleryPosters(cUIEngine* engine, signed char idx, int inStore)
    : cFEStateRewardGalleryBase(engine, idx, inStore, 3)
{
    mNumTotalRewards = 0;
    mpDBPosters = 0;
    for (int i = 42; i >= 0; i--) {
        mpPosters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
/**
 * Returns the posters gallery's icon file name, "data/char/rwrdps2.big|poster_icon.ssh" (str_data_char_rwrdps2_big_poster_icon_ssh).
 *
 * Vtable slot 25 of the posters vtable cFEStateRewardGalleryPosters_vtbl.
 *
 * @return str_data_char_rwrdps2_big_poster_icon_ssh
 */
const char* cFEStateRewardGalleryPosters::getIconsFileName()
{
    return "data/char/rwrdps2.big|poster_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__28cFEStateRewardGalleryPostersi);
#ifdef SKIP_ASM
/**
 * Looks up the icon of a poster in the gallery's icon table by the first 4 characters of the reward's icon name.
 *
 * Vtable slot 26 of the posters vtable cFEStateRewardGalleryPosters_vtbl. Takes the reward record in list entry
 * @p i (+0xA28), copies 4 characters of the name its word at +8 points to into a terminated buffer and calls
 * cFEStateRewardGalleryBase_getIconID(), whose handle it returns (cFEStateRewardGalleryBase::updateHighlither reads
 * it).
 *
 * @param i  index into the gallery's reward list
 * @return the icon's handle, or -1 when the table has no icon of that name
 */
int cFEStateRewardGalleryPosters::getIconID(int i)
{
    char buf[5];
    tPosterInfo* reward = (tPosterInfo*)((void*)mpPosters[i]);
    strncpy(buf, (const char*)reward->mpIconName, 4);
    buf[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(buf);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
/**
 * Builds the posters gallery's reward list from the reward database.
 *
 * Vtable slot 28 of the posters vtable cFEStateRewardGalleryPosters_vtbl. The count comes from
 * cBERewardInterface::getTotalNumPosters() on the reward interface (kind 13); mpDBPosters is the database's mpPosters
 * (cBERewardInterface::getDB()); entry k of mpPosters gets &mpDBPosters[k] (16-byte reward records) and
 * mNumTotalRewards counts them. There is no check against the 43 entries the object has room for.
 */
void cFEStateRewardGalleryPosters::allocRewards()
{
    int n = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->getTotalNumPosters();
    mNumTotalRewards = 0;
    mpDBPosters = cBERewardInterface::getDB()->mpPosters;
    for (int i = 0; i < n; i++) {
        mpPosters[mNumTotalRewards++] = &mpDBPosters[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
/**
 * Clears the posters gallery's reward list: mNumTotalRewards, mpDBPosters and the 43 entries of mpPosters.
 *
 * Vtable slot 29 of the posters vtable cFEStateRewardGalleryPosters_vtbl.
 */
void cFEStateRewardGalleryPosters::purgeRewards()
{
    int i;
    mNumTotalRewards = 0;
    mpDBPosters = 0;
    for (i = 42; i >= 0; i--) {
        mpPosters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __33cFEStateRewardGalleryTradingCardsP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the trading-card reward gallery (reward type kRewardCard), which cFECustom_getNextState allocates (3064
 * bytes) under the tag "cFEStateRewardGalleryTradingCards".
 *
 * Runs the gallery base constructor cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() with type kRewardCard,
 * installs vtable cFEStateRewardGalleryTradingCards_vtbl and clears the list base (+0xA24) and the 116 list entries
 * from +0xA28.
 *
 * @param engine  the UI engine
 * @param idx     user number
 * @param inStore      nonzero when opened from the lodge (cFECustom_getNextState passes gInLodge); cFEStateRewardGalleryBase::cFEStateRewardGalleryBase then sets
 *                the store number (+0x8F0) from the player's last hub
 */
cFEStateRewardGalleryTradingCards::cFEStateRewardGalleryTradingCards(cUIEngine* engine, signed char idx, int inStore)
    : cFEStateRewardGalleryBase(engine, idx, inStore, 4)
{
    mpDBTradingCards = 0;
    for (int i = 115; i >= 0; i--) {
        mpTradingCards[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
/**
 * Returns the trading-card gallery's icon file name, "data/char/rwrdps2.big|tradingcard_icon.ssh" (str_data_char_rwrdps2_big_tradingcard_icon_s).
 *
 * Vtable slot 25 of the trading-card vtable cFEStateRewardGalleryTradingCards_vtbl.
 *
 * @return str_data_char_rwrdps2_big_tradingcard_icon_s
 */
const char* cFEStateRewardGalleryTradingCards::getIconsFileName()
{
    return "data/char/rwrdps2.big|tradingcard_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__33cFEStateRewardGalleryTradingCardsi);
#ifdef SKIP_ASM
/**
 * Looks up the icon of a trading card in the gallery's icon table by the first 4 characters of the reward's icon name.
 *
 * Vtable slot 26 of the trading-card vtable cFEStateRewardGalleryTradingCards_vtbl. Takes the reward record in list
 * entry @p i (+0xA28), copies 4 characters of the name its word at +8 points to into a terminated buffer and calls
 * cFEStateRewardGalleryBase_getIconID(), whose handle it returns (cFEStateRewardGalleryBase::updateHighlither reads
 * it).
 *
 * @param i  index into the gallery's reward list
 * @return the icon's handle, or -1 when the table has no icon of that name
 */
int cFEStateRewardGalleryTradingCards::getIconID(int i)
{
    char buf[5];
    tTradingCardInfo* reward = (tTradingCardInfo*)((void*)mpTradingCards[i]);
    strncpy(buf, (const char*)reward->mpIconName, 4);
    buf[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(buf);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
/**
 * Builds the trading-card gallery's reward list from the reward database.
 *
 * Vtable slot 28 of the trading-card vtable cFEStateRewardGalleryTradingCards_vtbl. The count comes from
 * cBERewardInterface::getTotalNumTradingCards() on the reward interface (kind 13); mpDBTradingCards is the database's
 * mpTradingCards (cBERewardInterface::getDB()); entry k of mpTradingCards gets &mpDBTradingCards[k] (16-byte reward
 * records) and mNumTotalRewards counts them. There is no check against the 116 entries the object has room for.
 */
void cFEStateRewardGalleryTradingCards::allocRewards()
{
    int n = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->getTotalNumTradingCards();
    mNumTotalRewards = 0;
    mpDBTradingCards = cBERewardInterface::getDB()->mpTradingCards;
    for (int i = 0; i < n; i++) {
        mpTradingCards[mNumTotalRewards++] = &mpDBTradingCards[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
/**
 * Clears the trading-card gallery's reward list: mNumTotalRewards, mpDBTradingCards and the 116 entries of
 * mpTradingCards.
 *
 * Vtable slot 29 of the trading-card vtable cFEStateRewardGalleryTradingCards_vtbl.
 */
void cFEStateRewardGalleryTradingCards::purgeRewards()
{
    int i;
    mNumTotalRewards = 0;
    mpDBTradingCards = 0;
    for (i = 115; i >= 0; i--) {
        mpTradingCards[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __32cFEStateRewardGalleryConceptArtsP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the art reward gallery (reward type kRewardArt), which cFECustom_getNextState allocates (3000 bytes) under
 * the tag "cFEStateRewardGalleryConceptArts".
 *
 * Runs the gallery base constructor cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() with type kRewardArt,
 * installs vtable cFEStateRewardGalleryConceptArts_vtbl and clears the list base (+0xA24) and the 100 list entries from
 * +0xA28.
 *
 * @param engine  the UI engine
 * @param idx     user number
 * @param inStore      nonzero when opened from the lodge (cFECustom_getNextState passes gInLodge); cFEStateRewardGalleryBase::cFEStateRewardGalleryBase then sets
 *                the store number (+0x8F0) from the player's last hub
 */
cFEStateRewardGalleryConceptArts::cFEStateRewardGalleryConceptArts(cUIEngine* engine, signed char idx, int inStore)
    : cFEStateRewardGalleryBase(engine, idx, inStore, 5)
{
    mpDBConceptArts = 0;
    for (int i = 99; i >= 0; i--) {
        mpConceptArts[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
/**
 * Returns the art gallery's icon file name, "data/char/rwrdps2.big|gallery_icon.ssh" (str_data_char_rwrdps2_big_gallery_icon_ssh).
 *
 * Vtable slot 25 of the art vtable cFEStateRewardGalleryConceptArts_vtbl.
 *
 * @return str_data_char_rwrdps2_big_gallery_icon_ssh
 */
const char* cFEStateRewardGalleryConceptArts::getIconsFileName()
{
    return "data/char/rwrdps2.big|gallery_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__32cFEStateRewardGalleryConceptArtsi);
#ifdef SKIP_ASM
/**
 * Looks up the icon of an art reward in the gallery's icon table by the first 4 characters of the reward's icon name.
 *
 * Vtable slot 26 of the art vtable cFEStateRewardGalleryConceptArts_vtbl. Takes the reward record in list entry
 * @p i (+0xA28), copies 4 characters of the name its word at +8 points to into a terminated buffer and calls
 * cFEStateRewardGalleryBase_getIconID(), whose handle it returns (cFEStateRewardGalleryBase::updateHighlither reads
 * it).
 *
 * @param i  index into the gallery's reward list
 * @return the icon's handle, or -1 when the table has no icon of that name
 */
int cFEStateRewardGalleryConceptArts::getIconID(int i)
{
    char buf[5];
    tConceptArtInfo* reward = (tConceptArtInfo*)((void*)mpConceptArts[i]);
    strncpy(buf, (const char*)reward->mpIconName, 4);
    buf[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(buf);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
/**
 * Builds the art gallery's reward list from the reward database.
 *
 * Vtable slot 28 of the art vtable cFEStateRewardGalleryConceptArts_vtbl. The count comes from
 * cBERewardInterface::getTotalNumConceptArts() on the reward interface (kind 13); mpDBConceptArts is the database's
 * mpConceptArts (cBERewardInterface::getDB()); entry k of mpConceptArts gets &mpDBConceptArts[k] (16-byte reward
 * records) and mNumTotalRewards counts them. There is no check against the 100 entries the object has room for.
 */
void cFEStateRewardGalleryConceptArts::allocRewards()
{
    int n = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->getTotalNumConceptArts();
    mNumTotalRewards = 0;
    mpDBConceptArts = cBERewardInterface::getDB()->mpConceptArts;
    for (int i = 0; i < n; i++) {
        mpConceptArts[mNumTotalRewards++] = &mpDBConceptArts[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
/**
 * Clears the art gallery's reward list: mNumTotalRewards, mpDBConceptArts and the 100 entries of mpConceptArts.
 *
 * Vtable slot 29 of the art vtable cFEStateRewardGalleryConceptArts_vtbl.
 */
void cFEStateRewardGalleryConceptArts::purgeRewards()
{
    int i;
    mNumTotalRewards = 0;
    mpDBConceptArts = 0;
    for (i = 99; i >= 0; i--) {
        mpConceptArts[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __27cFEStateRewardGalleryVideosP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the video reward gallery (reward type kRewardVideo), which cFECustom_getNextState allocates (2608 bytes)
 * under the tag "cFEStateRewardGalleryVideos".
 *
 * Runs the gallery base constructor cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() with type kRewardVideo,
 * installs vtable cFEStateRewardGalleryVideos_vtbl and clears the list base (+0xA24) and the 2 list entries from +0xA28
 * (the object has room for only 2).
 *
 * @param engine  the UI engine
 * @param idx     user number
 * @param inStore      nonzero when opened from the lodge (cFECustom_getNextState passes gInLodge); cFEStateRewardGalleryBase::cFEStateRewardGalleryBase then sets
 *                the store number (+0x8F0) from the player's last hub
 */
cFEStateRewardGalleryVideos::cFEStateRewardGalleryVideos(cUIEngine* engine, signed char idx, int inStore)
    : cFEStateRewardGalleryBase(engine, idx, inStore, 6)
{
    mpDBVideos = 0;
    for (int i = 1; i >= 0; i--) {
        mpVideos[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
/**
 * Returns the video gallery's icon file name, "data/char/rwrdps2.big|video_icon.ssh" (str_data_char_rwrdps2_big_video_icon_ssh).
 *
 * Vtable slot 25 of the video vtable cFEStateRewardGalleryVideos_vtbl.
 *
 * @return str_data_char_rwrdps2_big_video_icon_ssh
 */
const char* cFEStateRewardGalleryVideos::getIconsFileName()
{
    return "data/char/rwrdps2.big|video_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__27cFEStateRewardGalleryVideosi);
#ifdef SKIP_ASM
/**
 * Looks up the icon of a video reward in the gallery's icon table by the first 4 characters of the reward's icon name.
 *
 * Vtable slot 26 of the video vtable cFEStateRewardGalleryVideos_vtbl. Takes the reward record in list entry @p i
 * (+0xA28), copies 4 characters of the name its word at +8 points to into a terminated buffer and calls
 * cFEStateRewardGalleryBase_getIconID(), whose handle it returns (cFEStateRewardGalleryBase::updateHighlither reads
 * it).
 *
 * @param i  index into the gallery's reward list
 * @return the icon's handle, or -1 when the table has no icon of that name
 */
int cFEStateRewardGalleryVideos::getIconID(int i)
{
    char buf[5];
    tVideoInfo* reward = (tVideoInfo*)mpVideos[i];
    strncpy(buf, (const char*)reward->mpIconName, 4);
    buf[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(buf);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
/**
 * Builds the video gallery's reward list from the reward database.
 *
 * Vtable slot 28 of the video vtable cFEStateRewardGalleryVideos_vtbl. The count comes from
 * cBERewardInterface::getTotalNumVideos() on the reward interface (kind 13); mpDBVideos is the database's mpVideos
 * (cBERewardInterface::getDB()); entry k of mpVideos gets &mpDBVideos[k] (16-byte reward records) and mNumTotalRewards
 * counts them. There is no check against the 2 entries the object has room for, so more than 2 videos in the database
 * would overrun it.
 */
void cFEStateRewardGalleryVideos::allocRewards()
{
    int n = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->getTotalNumVideos();
    mNumTotalRewards = 0;
    mpDBVideos = cBERewardInterface::getDB()->mpVideos;
    for (int i = 0; i < n; i++) {
        mpVideos[mNumTotalRewards++] = &mpDBVideos[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
/**
 * Clears the video gallery's reward list: mNumTotalRewards, mpDBVideos and the 2 entries of mpVideos.
 *
 * Vtable slot 29 of the video vtable cFEStateRewardGalleryVideos_vtbl.
 */
void cFEStateRewardGalleryVideos::purgeRewards()
{
    int i;
    mNumTotalRewards = 0;
    mpDBVideos = 0;
    for (i = 1; i >= 0; i--) {
        mpVideos[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __25cFEStateRewardGalleryToysP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the toy reward gallery (reward type kRewardToy), which cFECustom_getNextState allocates (2712 bytes) under
 * the tag "cFEStateRewardGalleryToys".
 *
 * Runs the gallery base constructor cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() with type kRewardToy,
 * installs vtable cFEStateRewardGalleryToys_vtbl and clears the list base (+0xA24) and the 28 list entries from +0xA28.
 *
 * @param engine  the UI engine
 * @param idx     user number
 * @param inStore      nonzero when opened from the lodge (cFECustom_getNextState passes gInLodge); cFEStateRewardGalleryBase::cFEStateRewardGalleryBase then sets
 *                the store number (+0x8F0) from the player's last hub
 */
cFEStateRewardGalleryToys::cFEStateRewardGalleryToys(cUIEngine* engine, signed char idx, int inStore)
    : cFEStateRewardGalleryBase(engine, idx, inStore, 7)
{
    mpDBToys = 0;
    for (int i = 27; i >= 0; i--) {
        mpToys[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
/**
 * Returns the toy gallery's icon file name, "data/char/rwrdps2.big|toy_icon.ssh" (str_data_char_rwrdps2_big_toy_icon_ssh).
 *
 * Vtable slot 25 of the toy vtable cFEStateRewardGalleryToys_vtbl.
 *
 * @return str_data_char_rwrdps2_big_toy_icon_ssh
 */
const char* cFEStateRewardGalleryToys::getIconsFileName()
{
    return "data/char/rwrdps2.big|toy_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__25cFEStateRewardGalleryToysi);
#ifdef SKIP_ASM
/**
 * Looks up the icon of a toy in the gallery's icon table by the first 4 characters of the reward's icon name.
 *
 * Vtable slot 26 of the toy vtable cFEStateRewardGalleryToys_vtbl. Takes the reward record in list entry @p i
 * (+0xA28), copies 4 characters of the name its word at +8 points to into a terminated buffer and calls
 * cFEStateRewardGalleryBase_getIconID(), whose handle it returns (cFEStateRewardGalleryBase::updateHighlither reads
 * it).
 *
 * @param i  index into the gallery's reward list
 * @return the icon's handle, or -1 when the table has no icon of that name
 */
int cFEStateRewardGalleryToys::getIconID(int i)
{
    char buf[5];
    tToyInfo* reward = (tToyInfo*)((void*)mpToys[i]);
    strncpy(buf, (const char*)reward->mpIconName, 4);
    buf[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(buf);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
/**
 * Builds the toy gallery's reward list from the reward database.
 *
 * Vtable slot 28 of the toy vtable cFEStateRewardGalleryToys_vtbl. The count comes from
 * cBERewardInterface::getTotalNumToys() on the reward interface (kind 13); mpDBToys is the database's mpToys
 * (cBERewardInterface::getDB()); entry k of mpToys gets &mpDBToys[k] (16-byte reward records) and mNumTotalRewards
 * counts them. There is no check against the 28 entries the object has room for.
 */
void cFEStateRewardGalleryToys::allocRewards()
{
    int n = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->getTotalNumToys();
    mNumTotalRewards = 0;
    mpDBToys = cBERewardInterface::getDB()->mpToys;
    for (int i = 0; i < n; i++) {
        mpToys[mNumTotalRewards++] = &mpDBToys[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
/**
 * Clears the toy gallery's reward list: mNumTotalRewards, mpDBToys and the 28 entries of mpToys.
 *
 * Vtable slot 29 of the toy vtable cFEStateRewardGalleryToys_vtbl.
 */
void cFEStateRewardGalleryToys::purgeRewards()
{
    int i;
    mNumTotalRewards = 0;
    mpDBToys = 0;
    for (i = 27; i >= 0; i--) {
        mpToys[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __31cFEStateRewardGalleryCheatCharsP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the cheat-character reward gallery (reward type kRewardCheatChar), which cFECustom_getNextState allocates
 * (2712 bytes) under the tag "cFEStateRewardGalleryCheatChars".
 *
 * Runs the gallery base constructor cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() with type kRewardCheatChar,
 * installs vtable cFEStateRewardGalleryCheatChars_vtbl and clears the list base (+0xA24) and the 28 list entries from
 * +0xA28. This gallery keeps the base icon-file and icon-id slots (no icon file) and supplies texture elements instead
 * (slot 27, cFEStateRewardGalleryCheatChars::getTextureElement).
 *
 * @param engine  the UI engine
 * @param idx     user number
 * @param inStore      nonzero when opened from the lodge (cFECustom_getNextState passes gInLodge); cFEStateRewardGalleryBase::cFEStateRewardGalleryBase then sets
 *                the store number (+0x8F0) from the player's last hub
 */
cFEStateRewardGalleryCheatChars::cFEStateRewardGalleryCheatChars(cUIEngine* engine, signed char idx, int inStore)
    : cFEStateRewardGalleryBase(engine, idx, inStore, 8)
{
    mpDBCheatChars = 0;
    for (int i = 27; i >= 0; i--) {
        mpCheatChars[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__31cFEStateRewardGalleryCheatChars);
#ifdef SKIP_ASM
/**
 * Builds the cheat-character gallery's reward list from the reward database.
 *
 * Vtable slot 28 of the cheat-character vtable cFEStateRewardGalleryCheatChars_vtbl. The count comes from
 * cBERewardInterface::getTotalNumCheatChars() on the reward interface (kind 13); mpDBCheatChars is the database's
 * mpCheatChars (cBERewardInterface::getDB()); entry k of mpCheatChars gets &mpDBCheatChars[k] (16-byte reward records)
 * and mNumTotalRewards counts them. There is no check against the 28 entries the object has room for.
 */
void cFEStateRewardGalleryCheatChars::allocRewards()
{
    int n = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->getTotalNumCheatChars();
    mNumTotalRewards = 0;
    mpDBCheatChars = cBERewardInterface::getDB()->mpCheatChars;
    for (int i = 0; i < n; i++) {
        mpCheatChars[mNumTotalRewards++] = &mpDBCheatChars[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__31cFEStateRewardGalleryCheatChars);
#ifdef SKIP_ASM
/**
 * Clears the cheat-character gallery's reward list: mNumTotalRewards, mpDBCheatChars and the 28 entries of
 * mpCheatChars.
 *
 * Vtable slot 29 of the cheat-character vtable cFEStateRewardGalleryCheatChars_vtbl.
 */
void cFEStateRewardGalleryCheatChars::purgeRewards()
{
    int i;
    mNumTotalRewards = 0;
    mpDBCheatChars = 0;
    for (i = 27; i >= 0; i--) {
        mpCheatChars[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getTextureElement__31cFEStateRewardGalleryCheatCharsi);
#ifdef SKIP_ASM
/**
 * Looks up the texture element shown for a cheat character: the reward's name hashed and found in the UI engine's
 * texture bank.
 *
 * Vtable slot 27 of the cheat-character vtable cFEStateRewardGalleryCheatChars_vtbl (the other galleries keep the
 * base slot). Hashes the string at +4 of the reward record in list entry @p i (+0xA28) with GetHashValue32() and
 * looks it up in mpEngine's texture bank (+0x58, cUITextureBank::getElementByHashname);
 * cFEStateRewardGalleryBase::updateHighlither stores the element in the highlighted cell's mpTextureElem.
 *
 * @param i  index into the gallery's reward list
 * @return the texture element of that reward's name
 */
const cTextureElement* cFEStateRewardGalleryCheatChars::getTextureElement(int i)
{
    cUIEngine* obj = mpEngine;
    tCheatCharInfo* reward = (tCheatCharInfo*)((void*)mpCheatChars[i]);
    int textureHash = GetHashValue32(reward->mpIconName);
    return obj->mTextureBank.getElementByHashname(textureHash);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __21cFEStatePreviewRewardP9cUIEngineP8cUIStateSc);
#ifdef SKIP_ASM
/**
 * Constructs the reward preview state (vtable cFEStatePreviewReward_vtbl, state id 0x30) for a user.
 *
 * Runs the cUIState constructor cUIState_cUIState1(), sets mHashName to 0x30, the vtable, mUserNum and mCtrlBits
 * (cFECustom::getPlayerCtrlMask on *mpEngine); clears the three bitmap pointers (+0x48) and the three shape-frame pointers (+0x54) and
 * the reward (+0x60); stores the player's character id (cBENewPlayerInterface::getPlayerCharID, interface kind 1) in
 * +0x64; and sets the reward type (+0x68), the file slot (+0x6C), the texture handle (+0x70) and the shape index
 * (+0x74) to -1. Called by cFEStateRewardGalleryBase::showReward.
 *
 * @param engine  the UI engine
 * @param owner   the parent state (the reward gallery)
 * @param player  user number
 */
cFEStatePreviewReward::cFEStatePreviewReward(cUIEngine* engine, cUIState* owner, signed char player)
    : cFEState(engine, owner)
{
    signed char idx = player;
    int i;
    mHashName = 0x30;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    for (i = 0; i < 3; i++) {
        mpIcon[i] = 0;
        mpGroup[i] = 0;
    }
    mpReward = 0;
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
    mRewardType = -1;
    mTextureFileIndex = -1;
    mTextureID = -1;
    mOrientation = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", _$_21cFEStatePreviewReward);
#ifdef SKIP_ASM
/**
 * Destroys a reward preview: frees its texture and releases its file slot (cFEBoltFileManager::releaseFile); its
 * cFEState and cUIState parts do the rest and free it when asked.
 */
cFEStatePreviewReward::~cFEStatePreviewReward()
{
    int id = mTextureID;
    if (id >= 0) {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->RemoveTexture(id);
    }
    int slot = mTextureFileIndex;
    if (slot >= 0) {
        ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->releaseFile(mCharID, slot);
    }
    mTextureFileIndex = -1;
    mTextureID = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__21cFEStatePreviewReward);
#ifdef SKIP_ASM
/**
 * Creates the reward preview screen ("130rewardposter") and sets flag 8 on its "Menu" object.
 */
void cFEStatePreviewReward::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("130rewardposter"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (((void*)obj) != 0) {
        *(int*)&obj->mAttrMenu |= 8;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__21cFEStatePreviewRewardP8cUIThing);
#ifdef SKIP_ASM
/**
 * Binds the preview screen's widgets as they are created: icon and title by reward type, the name, and the
 * frames.
 *
 * The reward picture (mTextureID) goes into the square, horizontal or vertical bitmap chosen by mOrientation, and
 * that frame is shown. The name comes from the reward record's first word (its mNameStringID).
 *
 * @param w  the widget being created, or 0
 */
void cFEStatePreviewReward::onWidgetCreate(cUIThing* w)
{
    if (w == 0)
        return;

    int hash = w->mHashName;
    if (hash == GetHashValue32("Poster icon")) {
        switch (mRewardType) {
        case kRewardPoster:
            {
                cUIEngine* ui = mpEngine;
                int iconHash = GetHashValue32("poster icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(iconHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardCard:
            {
                cUIEngine* ui = mpEngine;
                int iconHash = GetHashValue32("trading card icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(iconHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardArt:
            {
                cUIEngine* ui = mpEngine;
                int iconHash = GetHashValue32("art icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(iconHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        case kRewardToy:
            {
                cUIEngine* ui = mpEngine;
                int iconHash = GetHashValue32("toys icon");
                ((cUIIcon*)w)->mpTextureElem =
                    (const cTextureElement*)ui->mTextureBank.getElementByHashname(iconHash);
            }
            ((cUIIcon*)w)->mTextureID = -1;
            break;
        }
    } else if (hash == GetHashValue32("screentitle")) {
        switch (mRewardType) {
        case kRewardPoster:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPosters"));
            break;
        case kRewardCard:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTradeCard"));
            break;
        case kRewardArt:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNArt"));
            break;
        case kRewardVideo:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNVideo"));
            break;
        case kRewardToy:
            ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNToys"));
            break;
        }
    } else if (hash == GetHashValue32("reward name")) {
        switch (mRewardType) {
        case kRewardCard:
            w->setVisible(0);
            break;
        case kRewardPoster:
        case kRewardArt:
        case kRewardToy:
            ((cUIText*)w)->setAsciiString(*(char**)mpReward);
            break;
        case kRewardVideo:
            break;
        }
    } else if (hash == GetHashValue32("Square shape")) {
        mpGroup[0] = w;
        w->setVisible(0);
    } else if (hash == GetHashValue32("Horizontal shape")) {
        mpGroup[1] = w;
        w->setVisible(0);
    } else if (hash == GetHashValue32("Vertical shape")) {
        mpGroup[2] = w;
        w->setVisible(0);
    } else if (hash == GetHashValue32("Square bitmap")) {
        mpIcon[0] = (cUIIcon*)w;
    } else if (hash == GetHashValue32("Horizontal bitmap")) {
        mpIcon[1] = (cUIIcon*)w;
    } else if (hash == GetHashValue32("Vertical bitmap")) {
        mpIcon[2] = (cUIIcon*)w;
    }
    int sel = mOrientation;
    if (sel >= 0) {
        cUIIcon* item = mpIcon[sel];
        if (item != 0 && mpGroup[sel] != 0) {
            item->mTextureID = mTextureID;
            item->mpTextureElem = 0;
            cUIThing* frame = mpGroup[mOrientation];
            frame->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__21cFEStatePreviewRewardP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Swallows menu events kONNEXT, kONOPTION and kONMISC on the preview screen.
 *
 * @param menu  the menu (On Tour cUIMenu* pMenu), unused
 * @param event  menu event number (On Tour Event)
 * @return 0x100 for kONNEXT, kONOPTION and kONMISC, otherwise 0x101
 */
int cFEStatePreviewReward::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__21cFEStatePreviewReward);
#ifdef SKIP_ASM
extern "C" void updateTextureLoad__21cFEStatePreviewReward(cFEStatePreviewReward* self);

/**
 * Updates the reward preview, first finishing its preview picture load while one is pending.
 *
 * While the async slot at 0x6C is not negative, cFEStatePreviewReward::updateTextureLoad() checks the load; once it has loaded, the shape
 * is handed to GrMan, the slot is released and set to -1 and the preview widget shows it. Then runs the base
 * UI-state update cUIState::onUpdate().
 */
void cFEStatePreviewReward::onUpdate()
{
    if (mTextureFileIndex >= 0) {
        updateTextureLoad();
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onInputBegin__21cFEStatePreviewRewardP8cUIInput);
#ifdef SKIP_ASM
/**
 * Closes the preview when the input passes its vtable slot-6 test: plays UI sound 3, hides the frames,
 * transitions out.
 *
 * @param obj  the input (On Tour cUIInput* pInput)
 * @return true when the preview closes
 */
bool cFEStatePreviewReward::onInputBegin(cUIInput* obj)
{
    if (obj->isPrevious() != 0) {
    cUISoundInterface* sound = mpEngine->mpSound;
    if (sound == 0) {
        sound = &gUISoundNull;
    }
    if (sound != 0) {
        sound->playSound(3);
    }
    int i;
    for (i = 0; i < 3; i++) {
        cUIIcon* bitmap = mpIcon[i];
        if (bitmap != 0) {
            bitmap->setVisible(0);
        }
    }
    mpScreen->playFrame(mpScreen->getFrameByLabel(GetHashValue32("TransitionOut")), 1);
    mpEngine->mStateStack.pop(1);
    return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setReward__21cFEStatePreviewRewardiPv);
#ifdef SKIP_ASM
extern "C" void loadTexture__21cFEStatePreviewRewardPCc(cFEStatePreviewReward* self, const char* fileName);

/**
 * Sets the reward the preview shows and starts loading its picture.
 *
 * Stores @p kind in mRewardType and @p data in mpReward; for kRewardPoster, kRewardCard, kRewardArt and kRewardToy
 * loads the record's mpTextureFileName with cFEStatePreviewReward::loadTexture(). Videos (kRewardVideo) and other types
 * load nothing. Called by cFEStateRewardGalleryBase::showReward.
 *
 * @param kind  the reward type (3 posters, 4 trading cards, 5 art, 6 videos, 7 toys)
 * @param data  the 16-byte reward record
 */
void cFEStatePreviewReward::setReward(int kind, void* data)
{
    mRewardType = kind;
    mpReward = data;
    switch (kind) {
    case kRewardPoster:
        loadTexture(((tPosterInfo*)data)->mpTextureFileName);
        break;
    case kRewardCard:
        loadTexture(((tTradingCardInfo*)data)->mpTextureFileName);
        break;
    case kRewardArt:
        loadTexture(((tConceptArtInfo*)data)->mpTextureFileName);
        break;
    case kRewardToy:
        loadTexture(((tToyInfo*)data)->mpTextureFileName);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadTexture__21cFEStatePreviewRewardPCc);
#ifdef SKIP_ASM
/**
 * Requests the preview's picture file from the FE file table and keeps the slot in +0x6C.
 *
 * Calls cFEBoltFileManager_requestFile() on SSXApp->RealFE + 0x1A70 in the bank of the player's character (+0x64) with the name and
 * arguments 9, 1 and 0.
 *
 * @param fileName  the picture file name (the reward record's mpTextureFileName)
 */
void cFEStatePreviewReward::loadTexture(const char* fileName)
{
    mTextureFileIndex = cFEBoltFileManager_requestFile(
            SSXApp->RealFE->mBoltFileManager, mCharID, (void*)fileName, 9, 1, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateTextureLoad__21cFEStatePreviewReward);
#ifdef SKIP_ASM
/**
 * Finishes the preview picture load: registers the picture with GrMan, picks the square, horizontal or vertical frame
 * by its shape and shows the picture there.
 *
 * Returns at once until cFEBoltFileManager::isFileLoaded() reports the slot mTextureFileIndex (of mCharID's bank in the
 * FE file table) ready. Then takes the first shape of the loaded file (cFEBoltFileManager::getFileDataValue): its width
 * (+4) and height (+6) set mOrientation (1 when wider, 2 when taller, 0 when square); SHAPE_name() copies its name and
 * GrMan->AddTexture() registers it, the handle going into mTextureID. The file slot is released
 * (cFEBoltFileManager::releaseFile) and set to -1. When the bitmap (mpIcon) and the frame (mpGroup) for that shape both
 * exist, the bitmap's mTextureID becomes the handle with mpTextureElem 0 and the frame is shown (setVisible 1). Called
 * by cFEStatePreviewReward::onUpdate while the slot is >= 0.
 */
void cFEStatePreviewReward::updateTextureLoad()
{
    cFEBoltFileManager* mgr = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
    if (mgr->isFileLoaded(mCharID, mTextureFileIndex) == 0)
        return;
    SHAPEFILE* data = (SHAPEFILE*)mgr->getFileDataValue(mCharID, mTextureFileIndex);
    char* shapeHeader = (char*)data + ((sDataEnt001CFFF8*)&data->tbl[0].offset)[0].off;
    short shapeWidth = *(short*)(shapeHeader + 4);
    short shapeHeight = *(short*)(shapeHeader + 6);
    if (shapeHeight < shapeWidth)
        mOrientation = 1;
    else if (shapeWidth < shapeHeight)
        mOrientation = 2;
    else
        mOrientation = 0;
    tIconInfo ent;
    SHAPE_name(data, 0, &ent);
    ent.mName[4] = 0;
    mTextureID = GrMan->AddTexture((const SHAPE*)shapeHeader, (const char*)&ent, 0, 1, -1);
    mgr->releaseFile(mCharID, mTextureFileIndex);
    mTextureFileIndex = -1;
    cUIIcon* bitmap = mpIcon[mOrientation];
    if (bitmap != 0 && mpGroup[mOrientation] != 0) {
        bitmap->mTextureID = mTextureID;
        bitmap->mpTextureElem = 0;
        mpGroup[mOrientation]->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __19cFEStateVideoPlayerP9cUIEngineP8cUIStateSc);
#ifdef SKIP_ASM
/**
 * Constructs the full-screen video player state (state id 6, vtable cFEStateVideoPlayer_vtbl) used for reward videos and bonus
 * material.
 *
 * Runs the cUIState constructor cUIState_cUIState1(), sets mUserNum, empties the video (+0x48) and audio (+0x148) file
 * names, clears the movie player (+0x248) and the updated, rendered and stop-request flags (+0x274, +0x278, +0x27C),
 * enables input (+0x270 = 1), sets mHashName to 6, initialises the movie settings block at +0x24C (tMoviePlayOptions::SetDefaults) and
 * points its first two words at the two file-name buffers. cFEStateRewardGalleryBase::showReward and
 * cFEStateBonusMaterial::onWidgetEvent allocate it (640 bytes) under the tag "cFEStateVideoPlayer".
 *
 * @param engine  the UI engine
 * @param owner   the parent state
 * @param player  user number
 */
cFEStateVideoPlayer::cFEStateVideoPlayer(cUIEngine* engine, cUIState* owner, signed char player)
    : cFEState(engine, owner)
{
    char* title = mVideoFileName;
    char* body = mAudioFileName;
    mUserNum = player;
    title[0] = 0;
    body[0] = 0;
    mUpdatedOnce = 0;
    mRenderOnce = 0;
    mStopPending = 0;
    mpMoviePlayer = 0;
    mHashName = 6;
    mInterruptible = 1;
    mOptions.SetDefaults();
    *(char**)&mOptions = title;
    mOptions.sAudioFileName = (const char*)body;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", _$_19cFEStateVideoPlayer);
#ifdef SKIP_ASM
/**
 * Destroys the video player state: deletes its movie player (mpMoviePlayer) when there is one; its cFEState and
 * cUIState parts do the rest and free it when asked.
 */
cFEStateVideoPlayer::~cFEStateVideoPlayer()
{
    delete mpMoviePlayer;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
extern "C" void Start__19cFEStateVideoPlayer(cFEStateVideoPlayer* self);

/**
 * Creates the video player's movie player and starts playback.
 *
 * Vtable slot 4 of cFEStateVideoPlayer_vtbl (the create-screen slot; no screen is created). Allocates 68 bytes under the tag
 * "MoviePlayer", constructs them with cMoviePlayer::cMoviePlayer() into +0x248 and calls cFEStateVideoPlayer::Start().
 */
void cFEStateVideoPlayer::onCreateScreen()
{
    mpMoviePlayer = new ("MoviePlayer", 0, 0) cMoviePlayer;
    Start();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onDestroyScreen__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
/**
 * Deletes the video player's movie player (+0x248) with cMoviePlayer::~cMoviePlayer(player, 3), when there is one, and clears the
 * pointer.
 *
 * Vtable slot 5 of cFEStateVideoPlayer_vtbl.
 */
void cFEStateVideoPlayer::onDestroyScreen()
{
    void* moviePlayer = mpMoviePlayer;
    delete (cMoviePlayer*)moviePlayer;
    mpMoviePlayer = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onRender2D__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
/**
 * Draws the playing movie: with a movie player (+0x248), sets the rendered flag (+0x278) and calls
 * cMoviePlayer::asyncRender(player, 0); then runs cUIState::onRender2D().
 *
 * Vtable slot 15 of cFEStateVideoPlayer_vtbl.
 */
void cFEStateVideoPlayer::onRender2D()
{
    cMoviePlayer* moviePlayer = mpMoviePlayer;
    if (moviePlayer != 0) {
        mRenderOnce = 1;
        moviePlayer->asyncRender(0);
    }
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
extern "C" void Stop__19cFEStateVideoPlayer(cFEStateVideoPlayer* self);

/**
 * Steps the movie each frame and stops the player once the movie ends or a requested stop has been drawn.
 *
 * Vtable slot 12 of cFEStateVideoPlayer_vtbl. With a movie player (+0x248): sets the updated flag (+0x274), runs
 * cMoviePlayer::asyncUpdate(), and calls cFEStateVideoPlayer::Stop() when a stop was requested (+0x27C) and a frame has been drawn
 * since playback started (+0x278), or when the player's first word (its status) is nonzero. Then runs
 * cUIState::onUpdate().
 */
void cFEStateVideoPlayer::onUpdate()
{
    cMoviePlayer* moviePlayer = mpMoviePlayer;
    if (moviePlayer != 0) {
        mUpdatedOnce = 1;
        moviePlayer->asyncUpdate();
        if ((mStopPending != 0 && mRenderOnce != 0)
            || *(int*)mpMoviePlayer != 0) {
            Stop();
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onInputBegin__19cFEStateVideoPlayerP8cUIInput);
#ifdef SKIP_ASM
/**
 * Requests a stop of the video when the accept or back input (isNext / isPrevious of @p obj) fires while input
 * is enabled (+0x270).
 *
 * Vtable slot 8 of cFEStateVideoPlayer_vtbl. Sets the stop request (+0x27C); cFEStateVideoPlayer::onUpdate acts on it.
 *
 * @param obj  the input object
 * @return true when a stop was requested
 */
bool cFEStateVideoPlayer::onInputBegin(cUIInput* obj)
{
    if (mInterruptible != 0) {
        if (obj->isNext() || obj->isPrevious()) {
            mStopPending = 1;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setVideoSourceFiles__19cFEStateVideoPlayerPCcT1);
#ifdef SKIP_ASM
/**
 * Sets the files the video player plays: copies @p videoFile into +0x48 and @p audioFile into +0x148, or empties the
 * latter when it is 0.
 *
 * strcpy() without a length check into 256-byte buffers. Called by cFEStateRewardGalleryBase::showReward and
 * cFEStateBonusMaterial::onWidgetEvent right after the constructor cFEStateVideoPlayer::cFEStateVideoPlayer.
 *
 * @param videoFile  the video file name
 * @param audioFile  the audio file name, or 0 for none
 */
void cFEStateVideoPlayer::setVideoSourceFiles(const char* videoFile, const char* audioFile)
{
    strcpy((char*)&mVideoFileName, videoFile);
    if (audioFile != 0) {
        strcpy((char*)&mAudioFileName, audioFile);
    } else {
        *((char*)&mAudioFileName) = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", Start__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
/**
 * Starts the movie: turns the current song down, then opens and starts the movie player with the source files.
 *
 * Calls cMusicSys::PauseSong() on cAudioInterface::bxAudio() + 0x118 (it sets the current song's level to 0), sets the word at +0x254 of
 * the settings block to 1, opens the movie with cMoviePlayer::init() and the settings block (+0x24C), starts it with
 * cMoviePlayer::asyncPlay(), and clears the rendered (+0x278) and updated (+0x274) flags. Called by cFEStateVideoPlayer::onCreateScreen.
 */
void cFEStateVideoPlayer::Start()
{
    cAudioInterface::bxAudio()->PauseSong();
    mOptions.bSoundOn = 1;
    mpMoviePlayer->init(mOptions);
    mpMoviePlayer->asyncPlay();
    mRenderOnce = 0;
    mUpdatedOnce = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", Stop__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
/**
 * Stops the video player: restores the current song and closes the front state.
 *
 * Calls cMusicSys::ResumeSong() on cAudioInterface::bxAudio() + 0x118 (it sets the current song's level back to 0x1000), clears the stop
 * request (+0x27C), and marks the front state on the engine's state stack (mpEngine + 0x18) pending delete in mode 6
 * with cUIStateStack::pop(stack, 1). Called by cFEStateVideoPlayer::onUpdate.
 */
void cFEStateVideoPlayer::Stop()
{
    cAudioInterface::bxAudio()->ResumeSong();
    mStopPending = 0;
    mpEngine->mStateStack.pop(1);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __20cFEStateMountainRoomP9cUIEngineSc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).





extern "C" int getElementByHashname__14cUITextureBankUi(void* self, int id);



/**
 * Constructs the lodge's mountain (trophy) room state for a player and starts loading the character's peak
 * pass.
 *
 * Records the player's character, the highest unlocked peak (+0xB4), the rider's level (+0xB8) and that
 * peak's pass
 * item (+0xC0), loads the "dot_loc arrow" and "dot_visit arrow" textures, then starts the pass image load
 * (cFEStateMountainRoom::loadPeakPass).
 *
 * @param ui  the UI engine (On Tour cUIEngine* pEngine)
 * @param idx  the player number (On Tour userNum)
 */
cFEStateMountainRoom::cFEStateMountainRoom(cUIEngine* ui, signed char idx) : cFEState(ui)
{
    signed char pl = idx;
    mHashName = 43;
    cFEStateMountainRoom* room = this;
    room->mUserNum = pl;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(pl);
    room->mpPassGroup = 0;
    room->mpPassIcon = 0;
    room->mpHelpText = 0;
    for (int i = 4; i >= 0; i--) {
        room->mpRaceMarkers[i] = 0;
    }
    cUIIcon** row1 = room->mpRaceBackCountryMarkers;
    cUIIcon** row2 = room->mpFreestyleBackCountryMarkers;
    cUIIcon** row3 = room->mpSuperPipeMarkers;
    cUIIcon** row4 = room->mpBigAirMarkers;
    for (int i = 2; i >= 0; i--) {
        room->mpSlopeStyleMarkers[i] = 0;
    }
    for (int i = 2; i >= 0; i--) {
        row1[i] = 0;
    }
    for (int i = 2; i >= 0; i--) {
        row2[i] = 0;
    }
    for (int i = 2; i >= 0; i--) {
        row3[i] = 0;
    }
    for (int i = 2; i >= 0; i--) {
        row4[i] = 0;
    }
    room->mpDoneElem = 0;
    room->mpNotDoneElem = 0;
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    room->mCharID = iface->getPlayerCharID(room->mUserNum);
    for (int i = 0; i < 3; i++) {
        if (iface->isPeakLocked(room->mUserNum, room->mCharID, i) == 0) {
            room->mPeakNum = i;
        }
    }
    cBEStatInterface* iface3 = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    room->mLevel = iface3->getStatLevel(cBELibrary_getRiderIndex(room->mUserNum));
    cBERewardInterface* iface13 = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    char* item = iface13->getPeakPass(room->mPeakNum, room->mCharID);
    room->mTextureFileIndex = -1;
    room->mFrontTextureID = -1;
    room->mpPeakPassInfo = (tPeakPassInfo*)item;
    (*(int*)&room->mpNotDoneElem) = getElementByHashname__14cUITextureBankUi((char*)&ui->mTextureBank,
                                                                        GetHashValue32("dot_loc arrow"));
    (*(int*)&room->mpDoneElem) = getElementByHashname__14cUITextureBankUi((char*)&ui->mTextureBank,
                                                                     GetHashValue32("dot_visit arrow"));
    loadPeakPass();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", _$_20cFEStateMountainRoom);
#ifdef SKIP_ASM
/**
 * Destroys the mountain room: releases a pending pass-image load and frees the pass texture; its cFEState and cUIState
 * parts do the rest and free it when asked.
 */
cFEStateMountainRoom::~cFEStateMountainRoom()
{
    int slot = mTextureFileIndex;
    if (slot >= 0) {
        ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->releaseFile(mCharID, slot);
        mTextureFileIndex = -1;
    }
    int id = mFrontTextureID;
    if (id >= 0) {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->RemoveTexture(id);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__20cFEStateMountainRoom);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Creates the mountain room screen ("125mountainroom"), labels the peak numbers 1-3, and calls
 * cSSXAudio::SetFrontEndMusicMode(.., 7) on the audio system.
 */
void cFEStateMountainRoom::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("125mountainroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIText* textObj1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Numb 1"));
    if (textObj1 != 0) {
        textObj1->setAsciiString("1");
    }
    cUIText* textObj2 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Numb 2"));
    if (textObj2 != 0) {
        textObj2->setAsciiString("2");
    }
    cUIText* textObj3 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Numb 3"));
    if (textObj3 != 0) {
        textObj3->setAsciiString("3");
    }
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(7);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__20cFEStateMountainRoomP8cUIState);
#ifdef SKIP_ASM
// cFEState's focus handler, though cFEStateMountainRoom is declared as a plain cUIState
extern "C" void updateMarkers__20cFEStateMountainRoom(cFEStateMountainRoom* self);

/**
 * Refreshes the mountain room's event widgets, then gives the state focus.
 *
 * cFEStateMountainRoom::updateMarkers() shows one widget per event of the first two peaks on each of the three mountains, coloured by
 * the event's state for the room's player and character; cFEState::onGainFocus() is the base focus handling.
 *
 * @param pPrevState  the state that had focus before (On Tour: pPrevState), passed on to cFEState::onGainFocus()
 */
void cFEStateMountainRoom::onGainFocus(cUIState* pPrevState)
{
    updateMarkers();
    cFEState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__20cFEStateMountainRoomP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
// The array-initializer clear (memset) is a void libcall here.
extern "C" void memset_2(void* dst, int c, int n) __asm__("memset");

struct sName5_2AD0 { char c[5]; };
extern sName5_2AD0 str_nm1w_b[];

// Stores a widget the screen creates into its member and hides it (cUIThing::setVisible, slot 9).
template <class T> static inline void bindHidden(T*& member, cUIThing* pWidget)
{
    member = (T*)pWidget;
    pWidget->setVisible(0);
}

/**
 * Binds the mountain room's widgets by name as the screen creates them.
 *
 * Sets the title (kT_TITLETrophyRoom), stores the peak-pass group, its front and the help text, the event
 * markers
 * ("mrk_race_0" and the others), sets the level-number icon ("nm<level>w") and numbers the peak-pass and peak
 * entries
 * 0-3.
 *
 * @param pWidget  the widget being created
 */
void cFEStateMountainRoom::onWidgetCreate(cUIThing* pWidget)
{
    int widgetHash = pWidget->mHashName;
    if (widgetHash == GetHashValue32("screentitle")) {
        ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_TITLETrophyRoom"));
        return;
    }
    if (widgetHash == GetHashValue32("Group peak pass")) {
        bindHidden(mpPassGroup, pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("Front")) {
        bindHidden(mpPassFrontGroup, pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("peak pass")) {
        mpPassIcon = (cUIIcon*)pWidget;
        return;
    }
    if (widgetHash == GetHashValue32("level numb back") || widgetHash == GetHashValue32("level numb front")) {
        char buf[20];
        *(sName5_2AD0*)buf = str_nm1w_b[0];
        memset_2(buf + 5, 0, 15);
        cUIEngine* eng = mpEngine;
        buf[2] = *(unsigned char*)&mLevel + '0';
        int hash = GetHashValue32(buf);
        const cTextureElement* elem = eng->mTextureBank.getElementByHashname(hash);
        cUIIcon* icon = (cUIIcon*)pWidget;
        icon->mTextureID = -1;
        icon->mpTextureElem = elem;
        return;
    }
    if (widgetHash == GetHashValue32("mrk_race_0")) {
        bindHidden(mpRaceMarkers[0], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_race_1")) {
        bindHidden(mpRaceMarkers[1], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_race_2")) {
        bindHidden(mpRaceMarkers[2], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_race_3")) {
        bindHidden(mpRaceMarkers[3], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_race_4")) {
        bindHidden(mpRaceMarkers[4], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_slopestyle_0")) {
        bindHidden(mpSlopeStyleMarkers[0], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_slopestyle_1")) {
        bindHidden(mpSlopeStyleMarkers[1], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_slopestyle_2")) {
        bindHidden(mpSlopeStyleMarkers[2], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_superpipe_0")) {
        bindHidden(mpSuperPipeMarkers[0], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_superpipe_1")) {
        bindHidden(mpSuperPipeMarkers[1], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_superpipe_2")) {
        bindHidden(mpSuperPipeMarkers[2], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_racebackcountry_0")) {
        bindHidden(mpRaceBackCountryMarkers[0], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_racebackcountry_1")) {
        bindHidden(mpRaceBackCountryMarkers[1], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_racebackcountry_2")) {
        bindHidden(mpRaceBackCountryMarkers[2], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_freestylebackcountry_0")) {
        bindHidden(mpFreestyleBackCountryMarkers[0], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_freestylebackcountry_1")) {
        bindHidden(mpFreestyleBackCountryMarkers[1], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_freestylebackcountry_2")) {
        bindHidden(mpFreestyleBackCountryMarkers[2], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_bigair_0")) {
        bindHidden(mpBigAirMarkers[0], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_bigair_1")) {
        bindHidden(mpBigAirMarkers[1], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("mrk_bigair_2")) {
        bindHidden(mpBigAirMarkers[2], pWidget);
        return;
    }
    if (widgetHash == GetHashValue32("Peak pass text")) {
        pWidget->setMiscData(0);
        return;
    }
    if (widgetHash == GetHashValue32("peak1")) {
        pWidget->setMiscData(1);
        return;
    }
    if (widgetHash == GetHashValue32("peak2")) {
        pWidget->setMiscData(2);
        return;
    }
    if (widgetHash == GetHashValue32("peak3")) {
        pWidget->setMiscData(3);
        return;
    }
    if (widgetHash == GetHashValue32("helptext")) {
        bindHidden(mpHelpText, pWidget);
        return;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onInputBegin__20cFEStateMountainRoomP8cUIInput);
#ifdef SKIP_ASM
static inline int IsShown1D2EA0(char* self)
{
    char* w = *(char**)(self + 0x48);
    return w != 0 && ((*(int*)(w + 0x14) >> 6) & 1);
}

/**
 * Closes the peak-pass view when the input passes its vtable slot-6 test: plays UI sound 3 and hides the pass
 * group.
 *
 * @param widget  the input (On Tour cUIInput* pInput)
 * @return true when the peak pass was shown and is closed
 */
// Lodge menu: when the detail panel is shown and the widget accepts, plays the select sound and closes the panel.
bool cFEStateMountainRoom::onInputBegin(cUIInput* widget)
{
    if (IsShown1D2EA0(((char*)this))) {
    if (widget->isPrevious()) {
        cUISoundInterface* snd = mpEngine->mpSound;
        if (snd == 0) {
            snd = &gUISoundNull;
        }
        snd->playSound(3);
        cUIGroup* w = mpPassGroup;
        w->setVisible(0);
    }
    return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__20cFEStateMountainRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Swallows menu events 8 and 9 in the mountain room.
 *
 * @param menu  the menu (On Tour cUIMenu* pMenu), unused
 * @param key  menu event number (On Tour Event)
 * @return 0x100 for events 8 and 9, otherwise 0x101
 */
// Key filter: keys 8 and 9 return 0x100, every other key 0x101.
int cFEStateMountainRoom::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__20cFEStateMountainRoomP8cUIThingUi);
#ifdef SKIP_ASM
struct cUIText;


/**
 * Handles the mountain room menu: entry 0 shows the peak pass, entries 1-3 open that peak's trophy room.
 *
 * kONNEXT (select) opens the entry; kONPREV pushes the state the engine's custom interface gives for the entry
 * (getPrevState), if any; kONGAINFOCUS (highlight) shows the entry's help: view pass, view trophies, or peak 2/3
 * locked.
 *
 * @param w  the menu entry (its index at +0x18), or 0
 * @param msg  widget event number (On Tour Event)
 */
// Widget events of the mountain-room menu: opens sub-screens and updates the description text.
void cFEStateMountainRoom::onWidgetEvent(cUIThing* w, unsigned int msg)
{
    if (((char*)w) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        int idx = w->mMiscData;
        if (idx == 0) {
            showPassFront();
            break;
        }
        cUICustomInterface* custom = mpEngine->mpCustom;
        cUIState* nextState = custom->getNextState(this, idx - 1);
        mpEngine->mStateStack.push(nextState);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* custom = mpEngine->mpCustom;
        cUIState* nextState = custom->getPrevState(this, w->mMiscData);
        if (nextState == 0) {
            break;
        }
        mpEngine->mStateStack.push(nextState);
        break;
    }
    case cUIState::kONGAINFOCUS: {
        if (mpHelpText == 0) {
            break;
        }
        int stringId = 0;
        switch (w->mMiscData) {
        case 0:
            stringId = GetHashValue32("kT_HELPViewPass");
            break;
        case 1:
            stringId = GetHashValue32("kT_HELPViewTrophies");
            break;
        case 2:
            if (mPeakNum > 0) {
                stringId = GetHashValue32("kT_HELPViewTrophies");
            } else {
                stringId = GetHashValue32("kT_MAPHELPLockedPeak2");
            }
            break;
        case 3:
            if (mPeakNum >= 2) {
                stringId = GetHashValue32("kT_HELPViewTrophies");
            } else {
                stringId = GetHashValue32("kT_MAPHELPLockedPeak3");
            }
            break;
        }
        cUIText* helpText = mpHelpText;
        helpText->setVisible(1);
        mpHelpText->setUnicodeStringByID(stringId);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__20cFEStateMountainRoom);
#ifdef SKIP_ASM
extern "C" void updateTextureLoad__20cFEStateMountainRoom(cFEStateMountainRoom* self);

/**
 * Updates the mountain room, first finishing its picture load while one is pending.
 *
 * While the async slot at 0xBC is not -1, cFEStateMountainRoom::updateTextureLoad() checks the load; once it has loaded, the data is
 * handed to GrMan under the name "pass" and attached to the widget at 0x50, and the slot is released. Then runs
 * the base UI-state update cUIState::onUpdate().
 */
void cFEStateMountainRoom::onUpdate()
{
    if (~mTextureFileIndex != 0) {
        updateTextureLoad();
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadPeakPass__20cFEStateMountainRoom);
#ifdef SKIP_ASM
/**
 * Starts loading the mountain room's peak-pass picture, unless a load is already pending or there is no pass to show.
 *
 * Only when the load slot (+0xBC) is negative and the pass item (+0xC0) is set: asks the front end's file loader
 * (SSXApp->RealFE + 0x1A70, cFEBoltFileManager_requestFile) for the item's file (its word at +4) under the character id (+0xB0), with
 * arguments 10, 1, 0, and keeps the returned slot at +0xBC. cFEStateMountainRoom::onUpdate finishes the load through
 * cFEStateMountainRoom::updateTextureLoad.
 */
void cFEStateMountainRoom::loadPeakPass()
{
    if (mTextureFileIndex < 0) {
        tPeakPassInfo* item = mpPeakPassInfo;
        if (item != 0) {
            mTextureFileIndex = cFEBoltFileManager_requestFile(SSXApp->RealFE->mBoltFileManager, mCharID, item->mpTextureFileName,
                    10, 1, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateTextureLoad__20cFEStateMountainRoom);
#ifdef SKIP_ASM
extern "C" void showPassFront__20cFEStateMountainRoom(cFEStateMountainRoom* self);



static inline int isActive_31C0(cUIGroup* w)
{
    return w != 0 && w->mAttr.isVisible();
}

/**
 * Finishes the mountain room's peak-pass picture load: once the file is in, turns it into the "pass" texture, shows the
 * pass front when appropriate and releases the file.
 *
 * Does nothing without the pass icon (mpPassIcon) or while the loader (SSXApp->RealFE + 0x1A70) reports slot
 * mTextureFileIndex of character mCharID as not loaded (cFEBoltFileManager::isFileLoaded). Otherwise takes the shape file (cFEBoltFileManager::getFileDataValue),
 * creates the texture "pass" from its first shape (tbl[0].offset) through GrMan's virtual slot 46, and stores the
 * texture id in mFrontTextureID and in the icon (mTextureID, with mpTextureElem cleared). When the pass group (+0x48)
 * is visible (widget flag bit 6) and the pass-front group (+0x4C) is not, shows them
 * (cFEStateMountainRoom::showPassFront). Finally frees the loader slot (cFEBoltFileManager::releaseFile) and sets +0xBC to -1.
 *
 */
void cFEStateMountainRoom::updateTextureLoad()
{
    cFEBoltFileManager* mgr = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
    if (mpPassIcon == 0) {
        return;
    }
    if (mgr->isFileLoaded(mCharID, mTextureFileIndex) == 0) {
        return;
    }
    SHAPEFILE* fileData = (SHAPEFILE*)mgr->getFileDataValue(mCharID, mTextureFileIndex);
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    // ORIGINAL-PTR: a shape file's table holds each shape's byte offset from the start of the file (a file blob)
    int id = ps2GraphicsMan->AddTexture((const SHAPE*)((char*)fileData + fileData->tbl[0].offset), "pass", 0, 1, -1);
    cUIIcon* passIcon = mpPassIcon;
    mFrontTextureID = id;
    passIcon->mTextureID = id;
    passIcon->mpTextureElem = 0;
    cUIGroup* passGroup = mpPassGroup;
    if (isActive_31C0(passGroup)) {
        int both = 0;
        if (isActive_31C0(passGroup)) {
            cUIGroup* passFrontGroup = mpPassFrontGroup;
            if (passFrontGroup != 0) {
                both = passFrontGroup->mAttr.isVisible();
            }
        }
        if (!both) {
            showPassFront();
        }
    }
    mgr->releaseFile(mCharID, mTextureFileIndex);
    mTextureFileIndex = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", showPassFront__20cFEStateMountainRoom);
#ifdef SKIP_ASM
/**
 * Shows the mountain room's peak pass: the pass group (+0x48) always, the pass-front group (+0x4C) only when the front
 * texture exists (+0xC4 >= 0).
 *
 * Both through virtual slot 9 (show) of the widget's vtable at +0x8 with 1.
 */
void cFEStateMountainRoom::showPassFront()
{
    {
        cUIGroup* obj = mpPassGroup;
        obj->setVisible(1);
    }
    if (mFrontTextureID >= 0) {
        cUIGroup* obj = mpPassFrontGroup;
        obj->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateMarkers__20cFEStateMountainRoom);
#ifdef SKIP_ASM
struct sPeakEvent_3340 {
    signed char event;          // eBEGameEvent (be/beintreward.h); < 0 ends the peak's list
    signed char location;       // eBELocationID
};
extern sPeakEvent_3340 gMedalsInfo_2[][4][5] __asm__("gMedalsInfo");

// Gives a marker its done / not-done picture: the texture element, with no texture id.
static inline void setMarkerElem_3340(cUIIcon* marker, cTextureElement* elem)
{
    marker->mpTextureElem = elem;
    marker->mTextureID = -1;
}

// Pictures marker `count` of the list `markers` by the event's medal state st (below 4: done), shows it, and advances
// the count.
#define SHOW_MARKER_3340(markers, count)                                   \
    {                                                                      \
        if (st < 4)                                                        \
            setMarkerElem_3340(this->markers[count], this->mpDoneElem);    \
        else                                                               \
            setMarkerElem_3340(this->markers[count], this->mpNotDoneElem); \
        this->markers[count++]->setVisible(1);                             \
    }

/**
 * Fills the mountain room's event markers: one marker per event of the first two challenge groups of every peak,
 * showing a done or not-done picture.
 *
 * For peaks 0-2 and challenge groups 0 and 1 (groups 2 and 3, collectibles / big challenges and earnings, are skipped)
 * it walks the peak's challenge table gMedalsInfo until an entry's list selector is negative. getChallengeMedal gives the
 * entry's medal for the player (mUserNum) and character (mCharID); a value below 4 picks mpDoneElem, anything else
 * mpNotDoneElem. The selector picks the next free marker of one list: 0 race (mpRaceMarkers, 5), 1 slopestyle, 2
 * superpipe, 3 big air, 4 race backcountry, 5 freestyle backcountry (3 each). The marker gets the element (texture id
 * -1) and is shown (setVisible). The six counts are On Tour's raceCount, ssCount, hpCount, baCount, raceBACount and
 * freeBACount.
 */
void cFEStateMountainRoom::updateMarkers()
{
    int raceCount = 0;
    int ssCount = 0;
    int hpCount = 0;
    int baCount = 0;
    int raceBACount = 0;
    int freeBACount = 0;
    for (int peak = 0; peak < 3; peak++) {
        for (int trophy = 0; trophy < 4; trophy++) {
            if (trophy == kTROPHY_EXPLORE || trophy == kTROPHY_EARNINGS)
                continue;
            for (int i = 0; i < 5; i++) {
                int event = gMedalsInfo_2[peak][trophy][i].event;
                if (event < 0)
                    break;
                int charId = mCharID;
                unsigned int st = getChallengeMedal(mUserNum, charId, peak, trophy, i);
                if (event == kGAMEEVENT_RACE) {
                    SHOW_MARKER_3340(mpRaceMarkers, raceCount);
                } else if (event == kGAMEEVENT_SLOPESTYLE) {
                    SHOW_MARKER_3340(mpSlopeStyleMarkers, ssCount);
                } else if (event == kGAMEEVENT_SUPERPIPE) {
                    SHOW_MARKER_3340(mpSuperPipeMarkers, hpCount);
                } else if (event == kGAMEEVENT_BIGAIR) {
                    SHOW_MARKER_3340(mpBigAirMarkers, baCount);
                } else if (event == kGAMEEVENT_RIVALTIME) {
                    SHOW_MARKER_3340(mpRaceBackCountryMarkers, raceBACount);
                } else if (event == kGAMEEVENT_RIVALPOINTS) {
                    SHOW_MARKER_3340(mpFreestyleBackCountryMarkers, freeBACount);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __16cFEStatePeakRoomP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the lodge's peak room state (the list of one peak's trophies) for a player.
 *
 * Runs the cUIState constructor (cUIState_cUIState), sets mHashName to 44 and the vtable cFEStatePeakRoom_vtbl, stores the
 * player number @p userNum in mUserNum and that player's controller mask (cFECustom::getPlayerCtrlMask on the engine's
 * first word) in mCtrlBits. The character id (+0xDC) comes from the player interface (back-end interface 1,
 * cBENewPlayerInterface::getPlayerCharID), the peak (+0xE0) is @p peakNum; the widget pointers from +0x48 to +0xD0 are
 * cleared.
 *
 * @param engine  the UI engine (passed through to the cUIState constructor)
 * @param userNum  the player number (On Tour userNum)
 * @param peakNum  the peak (On Tour peakNum)
 */
cFEStatePeakRoom::cFEStatePeakRoom(cUIEngine* engine, signed char userNum, int peakNum) : cFEState(engine)
{
    signed char idx = userNum;
    mHashName = 44;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
    mPeakNum = peakNum;
    for (int i = 3; i >= 0; i--) {
        mpTrophyIcons[i] = 0;
    }
    for (int j = 0; j < 5; j++) {
        mpMedals[j] = 0;
        mpMedalsBackground[j] = 0;
        mpMedalsText[j] = 0;
        mpMedalsTextBackground[j] = 0;
        mpMedalsCheckMark[j] = 0;
        mpMedalsCrossMark[j] = 0;
    }
    mpHelpText = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__16cFEStatePeakRoom);
#ifdef SKIP_ASM
/**
 * Creates the peak (trophy) room screen ("126peakroom") and plays its first frame.
 */
void cFEStatePeakRoom::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("126peakroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__16cFEStatePeakRoomP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
extern char* str_HuF[];

/**
 * Binds the peak room's widgets by name: the peak title, check marks, help text, trophies and event grid.
 *
 * Each of the four trophy slots shows the trophy's icon when the player's character owns it and is hidden
 * otherwise; the six rows of event widgets start hidden.
 *
 * @param pWidget  the widget being created
 */
void cFEStatePeakRoom::onWidgetCreate(cUIThing* pWidget)
{
    int widgetHash = pWidget->mHashName;
    if (widgetHash == GetHashValue32("screentitle")) {
        int roomMode = mPeakNum;
        if (roomMode == kPEAK_3)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_Peak3name"));
        else if (roomMode == kPEAK_2)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_Peak2name"));
        else
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_Peak1name"));
    }
    if (widgetHash == GetHashValue32("check")) {
        mpCheckElem = ((cUIIcon*)pWidget)->mpTextureElem;
        return;
    }
    if (widgetHash == GetHashValue32("nocheck")) {
        mpNoCheckElem = ((cUIIcon*)pWidget)->mpTextureElem;
        return;
    }
    if (widgetHash == GetHashValue32("helptext")) {
        bindHidden(mpHelpText, pWidget);
        return;
    }
    cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    for (int i = 0; i < 4; i++) {
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::trophyWidgetNameTable[i])) {
            mpTrophyIcons[i] = (cUIIcon*)pWidget;
            if (iface->isTrophyOwned(mUserNum, mCharID, mPeakNum, i)) {
                char* info = iface->getTrophy(mPeakNum, i);
                cUIEngine* eng = mpEngine;
                int hash = GetHashValue32(*(char**)(info + 8));
                const cTextureElement* elem = eng->mTextureBank.getElementByHashname(hash);
                cUIIcon* icon = mpTrophyIcons[i];
                icon->mTextureID = -1;
                icon->mpTextureElem = elem;
            } else {
                mpTrophyIcons[i]->setVisible(0);
            }
            return;
        }
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::categoryWidgetNameTable[i])) {
            pWidget->setMiscData(i);
            return;
        }
    }
    for (int j = 0; j < 5; j++) {
        if (widgetHash == GetHashValue32(str_HuF[j])) {
            mpMedalsBackground[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::modelWidgetNameTable[j])) {
            mpMedals[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::textModelWidgetNameTable[j])) {
            mpMedalsText[j] = (cUIText*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::textBlockWidgetNameTable[j])) {
            mpMedalsTextBackground[j] = pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::checkWidgetNameTable[j])) {
            mpMedalsCheckMark[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (widgetHash == GetHashValue32(cFEStatePeakRoom::noCheckWidgetNameTable[j])) {
            mpMedalsCrossMark[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__16cFEStatePeakRoomP8cUIState);
#ifdef SKIP_ASM
/**
 * Gives the peak-room state focus using the base cUIState::onGainFocus().
 *
 * @param pPrevState  the state that had focus before, passed on
 */
void cFEStatePeakRoom::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__16cFEStatePeakRoomP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void updateHelpText__16cFEStatePeakRoomi(cFEStatePeakRoom* self, int id);
extern "C" void updateMedalsList__16cFEStatePeakRoomi(cFEStatePeakRoom* self, int id);


/**
 * Handles the peak room menu: select opens an owned trophy, kONPREV opens the factory's state for it,
 * highlight updates help.
 *
 * Both open through the engine's state factory with (peak << 16 | trophy); kONPREV first hides the four
 * trophy
 * slots. kONGAINFOCUS updates the help text and calls cFEStatePeakRoom::updateMedalsList().
 *
 * @param item  the menu entry (its trophy index at +0x18), or 0
 * @param key  widget event number (On Tour Event)
 */
void cFEStatePeakRoom::onWidgetEvent(cUIThing* item, unsigned int key)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (key) {
    case cUIState::kONNEXT:
        if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->isTrophyOwned(mUserNum, mCharID, mPeakNum,
                item->mMiscData) != 0) {
            cUICustomInterface* obj = mpEngine->mpCustom;
            void* nextState = obj->getNextState((cUIState*)this, (mPeakNum << 16) | item->mMiscData);
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    case cUIState::kONPREV: {
        int id = (mPeakNum << 16) | item->mMiscData;
        for (int i = 0; i < 4; i++) {
            cUIThing* listItem = mpTrophyIcons[i];
            if (listItem != 0) {
                listItem->setVisible(0);
            }
        }
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, id);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONGAINFOCUS:
        updateHelpText(item->mMiscData);
        updateMedalsList(item->mMiscData);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__16cFEStatePeakRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Filters the peak room's menu events: swallows kONOPTION and kONMISC and refuses kONNEXT on a trophy not yet owned.
 *
 * @param item  the menu (On Tour cUIMenu* pMenu)
 * @param key  menu event number (On Tour Event)
 * @param id  the menu item index (On Tour index)
 * @return 0x100 for kONOPTION and kONMISC, 0x10 for kONNEXT on an unowned trophy, otherwise 0x101
 */
int cFEStatePeakRoom::onWidgetMenu(cUIMenu* item, unsigned int key, unsigned int id)
{
    switch (key) {
    default:
        break;
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kONNEXT: {
        cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
        cUIThing* entry = (cUIThing*)item->mList.getByIndex(id);
        if (iface->isTrophyOwned(mUserNum, mCharID, mPeakNum, entry->mMiscData) == 0) {
            return 0x10;
        }
        break;
    }
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateHelpText__16cFEStatePeakRoomi);
#ifdef SKIP_ASM
/**
 * Sets the peak room's help line to select goal (trophy owned) or locked goal, and shows it.
 *
 * @param index  the trophy (On Tour trophyType)
 */
void cFEStatePeakRoom::updateHelpText(int index)
{
    if (mpHelpText != 0) {
        if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->isTrophyOwned(
                mUserNum, mCharID, mPeakNum, index) != 0) {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPSelectGoal"));
        } else {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELP_LockedGoal"));
        }
        ((cUIThing*)mpHelpText)->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateMedalsList__16cFEStatePeakRoomi);
#ifdef SKIP_ASM
/**
 * Fills the peak room's medal list for one trophy group of the current peak: a line per challenge with its name and,
 * when earned, the medal and a check mark, else a cross.
 *
 * First hides all six widget lists (mpMedals, mpMedalsBackground, mpMedalsText, mpMedalsTextBackground,
 * mpMedalsCheckMark, mpMedalsCrossMark). countPeakEvents counts the group's entries in the challenge table for the peak
 * (mPeakNum) and @p peak. For each entry: getChallengeMedal gives the medal for the player (mUserNum) and character
 * (mCharID), setChallengeName labels the line, and the name, its background and the medal background are shown. With a
 * medal (not -1) the icon takes the texture-bank element (mpEngine->mTextureBank) named by the medal record's
 * mpIconName (cBERewardInterface::getMedal on back-end interface 13) and is shown with the check mark; without one the
 * cross mark is shown.
 *
 * @param peak  the trophy group, 0-3 (On Tour trophyType): despite its name not a peak; the peak is mPeakNum
 */
void cFEStatePeakRoom::updateMedalsList(int peak)
{
    cFEStatePeakRoom* self = this;
    int n;
    cBERewardInterface* iface;
    int i;
    cUIIcon** icon = self->mpMedals;
    cUIIcon** box = self->mpMedalsBackground;
    cUIText** name = self->mpMedalsText;
    cUIThing** bar = self->mpMedalsTextBackground;
    cUIIcon** medal = self->mpMedalsCheckMark;
    cUIIcon** lock = self->mpMedalsCrossMark;
    n = countPeakEvents(self->mPeakNum, peak);
    for (int j = 0; j < 5; j++) {
        self->mpMedals[j]->setVisible(0);
        self->mpMedalsBackground[j]->setVisible(0);
        self->mpMedalsText[j]->setVisible(0);
        self->mpMedalsTextBackground[j]->setVisible(0);
        self->mpMedalsCheckMark[j]->setVisible(0);
        self->mpMedalsCrossMark[j]->setVisible(0);
    }
    iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    for (i = 0; i < n; i++) {
        int ch = getChallengeMedal(self->mUserNum, self->mCharID, self->mPeakNum, peak, i);
        setChallengeName(name[i], self->mPeakNum, peak, i);
        name[i]->setVisible(1);
        bar[i]->setVisible(1);
        box[i]->setVisible(1);
        if (ch != kMEDAL_NONE) {
            tMedalInfo* medalInfo = (tMedalInfo*)iface->getMedal(peak, ch);
            cUIEngine* eng = self->mpEngine;
            int hash = GetHashValue32(medalInfo->mpIconName);
            int textureElem = getElementByHashname__14cUITextureBankUi(&eng->mTextureBank, hash);
            cUIIcon* w = icon[i];
            *(int*)&w->mpTextureElem = textureElem;
            w->mTextureID = -1;
            icon[i]->setVisible(1);
            medal[i]->setVisible(1);
        } else {
            lock[i]->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __18cFEStateTrophyRoomP9cUIEngineScii);
#ifdef SKIP_ASM
/**
 * Constructs the lodge's trophy room state (one trophy and its medals) and starts loading their pictures.
 *
 * Runs the cUIState constructor (cUIState_cUIState), sets mHashName to 45 and the vtable cFEStateTrophyRoom_vtbl, stores
 * the player number (low byte of @p userNum) in mUserNum and that player's controller mask (cFECustom::getPlayerCtrlMask) in mCtrlBits, and
 * clears +0x48. The character id (+0x50) comes from the player interface (back-end interface 1,
 * cBENewPlayerInterface::getPlayerCharID), followed by a call of that interface's virtual slot 2. @p peakNum goes to +0x54
 * and @p trophyType to +0x58; the load count (+0x5C) is zeroed, the five texture ids (+0x60) and five loader slots (+0x74) are
 * set to -1 and so is +0x9C. Ends with cFEStateTrophyRoom::loadTextures, which starts the loads of the trophy picture and its up to four
 * medal pictures. The prelude's name `bank` for +0x58 is misleading: it is the trophy, passed to
 * cBERewardInterface::getTrophy / getMedal.
 *
 * @param engine  the UI engine (passed through to the cUIState constructor)
 * @param userNum  the player number (On Tour userNum)
 * @param peakNum  the peak (On Tour peakNum)
 * @param trophyType  the trophy within the peak (On Tour trophyType)
 */
cFEStateTrophyRoom::cFEStateTrophyRoom(cUIEngine* engine, signed char userNum, int peakNum, int trophyType)
    : cFEState(engine)
{
    signed char idx = userNum;
    mHashName = 45;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    cFEStateTrophyRoom* trophyRoom = this;
    trophyRoom->mpBigIcon = 0;
    cBENewPlayerInterface* pi = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    trophyRoom->mCharID = pi->getPlayerCharID(mUserNum);
    pi->discard();
    trophyRoom->mPeakNum = peakNum;
    trophyRoom->mTrophyType = trophyType;
    trophyRoom->mNumLoadingFiles = 0;
    for (int i = 0; i < 5; i++) {
        trophyRoom->mTextureIDs[i] = -1;
        trophyRoom->mTextureFileIndex[i] = -1;
    }
    trophyRoom->mCurSelection = -1;
    loadTextures();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
/**
 * Opens the trophy-room screen ("127trophyroom"), keeps it at 0x40 and plays its frame 0.
 */
void cFEStateTrophyRoom::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("127trophyroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

extern "C" void* onGainFocus__8cUIStateP8cUIState(void* self);

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__18cFEStateTrophyRoomP8cUIState);
#ifdef SKIP_ASM
/**
 * Gives the trophy-room state focus using the base cUIState::onGainFocus().
 */
void cFEStateTrophyRoom::onGainFocus(cUIState*)
{
    onGainFocus__8cUIStateP8cUIState(this);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__18cFEStateTrophyRoomP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void updateBigArt__18cFEStateTrophyRoomi(cFEStateTrophyRoom* self, int index);
void setChallengeName_view(void* text, int a1, int a2, int idx) __asm__("setChallengeName");

/**
 * Sets up the trophy room's widgets: the big icon, the stats text, the title and the trophy and event rows.
 *
 * "bitmap" is kept at 0x48 (On Tour mpBigIcon) and shows the selection (cFEStateTrophyRoom::updateBigArt, probably
 * updateBigArt); "stats" is kept at 0x4C and hidden. "screentitle" names the trophy type (0x58): kTROPHY_RACE,
 * kTROPHY_FREESTYLE, kTROPHY_EXPLORE, kTROPHY_EARNINGS. Rows "trophy" and "event_0" to "event_4" (misc data 0-5) and
 * "0text blocks" to "5text blocks" are hidden and made static past the peak's event count (countPeakEvents); "trophy"
 * shows the name from the reward interface and each event row its challenge name.
 *
 * @param w  the widget just created (its hash name is at +0x38)
 */
void cFEStateTrophyRoom::onWidgetCreate(cUIThing* w)
{
    int hashName = w->mHashName;
    if (hashName == GetHashValue32("bitmap")) {
        mpBigIcon = (cUIIcon*)((void*)w);
        updateBigArt(mCurSelection);
        return;
    }
    if (hashName == GetHashValue32("stats")) {
        mpStats = (cUIText*)((void*)w);
        w->setVisible(0);
        return;
    }
    if (hashName == GetHashValue32("screentitle")) {
        int id = 0;
        switch (mTrophyType) {
        case kTROPHY_EARNINGS:
            id = GetHashValue32("kT_TITLEEarningsTrophy");
            break;
        case kTROPHY_EXPLORE:
            id = GetHashValue32("kT_TITLEExploreTrophy");
            break;
        case kTROPHY_RACE:
            id = GetHashValue32("kT_TITLERaceTrophy");
            break;
        case kTROPHY_FREESTYLE:
            id = GetHashValue32("kT_TITLEFSTrophy");
            break;
        }
        ((cUIText*)w)->setUnicodeStringByID(id);
        return;
    }
    for (int i = 0; i < 6; i++) {
        if (hashName == GetHashValue32(cFEStateTrophyRoom::eventWidgetNameTable[i])) {
            int n = countPeakEvents(mPeakNum, mTrophyType);
            w->mMiscData = i;
            if (n < i) {
                w->setVisible(0);
                w->setStatic(1);
            } else if (i == 0) {
                ((cUIText*)w)->setAsciiString(
                        ((const tTrophyInfo*)((cBERewardInterface*)cBE::getBE()->getInterface(
                        13))->getTrophy(mPeakNum, mTrophyType))->mNameStringID);
            } else {
                setChallengeName_view(w, mPeakNum, mTrophyType, i - 1);
            }
        } else if (hashName == GetHashValue32(cFEStateTrophyRoom::textBlockWidgetNameTable[i])) {
            if (countPeakEvents(mPeakNum, mTrophyType) < i) {
                w->setVisible(0);
                w->setStatic(1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__18cFEStateTrophyRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the trophy-room menu's events: 0x100 for next, option and misc (6, 8, 9), else 0x101.
 *
 * cUIMenu::onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param Event  the menu event
 * @return 0x100 for kONNEXT, kONOPTION and kONMISC, otherwise 0x101
 */
int cFEStateTrophyRoom::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__18cFEStateTrophyRoomP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void updateStats__18cFEStateTrophyRoomi(cFEStateTrophyRoom* self, int index);

/**
 * Updates the big art and stats when a trophy row gets focus, and leaves the trophy room on back.
 *
 * kONGAINFOCUS (a row focused) stores the row's misc data as the selection (0x9C) and runs
 * cFEStateTrophyRoom::updateBigArt() and cFEStateTrophyRoom::updateStats() (probably On Tour updateBigArt and
 * updateStats). kONPREV (back) hides the big icon and pushes getPrevState's state for the peak (0x54).
 *
 * @param item  the widget that sent the event; nothing happens when null
 * @param msg  the widget event (kONGAINFOCUS focused, kONPREV back)
 */
void cFEStateTrophyRoom::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONPREV: {
        cUIIcon* w = mpBigIcon;
        if (w != 0) {
            w->setVisible(0);
        }
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, mPeakNum);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONGAINFOCUS:
        mCurSelection = item->mMiscData;
        updateBigArt(item->mMiscData);
        updateStats(item->mMiscData);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
extern "C" void updateTexturesLoad__18cFEStateTrophyRoom(cFEStateTrophyRoom* self);

/**
 * Updates the trophy room, first finishing any of its pending trophy picture loads.
 *
 * While the pending count at 0x5C is positive, cFEStateTrophyRoom::updateTexturesLoad() hands each of the five slots that has finished
 * loading to GrMan under the name "trph", releases it and decrements the count. Then runs the base UI-state
 * update cUIState::onUpdate().
 */
void cFEStateTrophyRoom::onUpdate()
{
    if (mNumLoadingFiles > 0) {
        updateTexturesLoad();
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateBigArt__18cFEStateTrophyRoomi);
#ifdef SKIP_ASM
/**
 * Shows the trophy room's big picture (+0x48, a cUIIcon) for a list row, or hides it.
 *
 * Row 0 is the trophy: its texture (+0x60[0]) is used when the character owns it (cBERewardInterface::isTrophyOwned on
 * reward interface 13 with mUserNum, character +0x50, peak +0x54 and trophy +0x58). Rows 1-4 are challenges:
 * getChallengeMedal gives the medal earned in challenge row - 1 (-1 for none) and the texture is +0x60[medal + 1]. With a
 * texture the icon is shown (setVisible, vtable slot 9) and gets mTextureID = it and mpTextureElem = 0; a negative @p
 * index or no texture hides it.
 *
 * @param index  the selected row (0 trophy, 1-4 challenges), or negative to hide
 */
void cFEStateTrophyRoom::updateBigArt(int index)
{
    int textureId;
    if (index < 0) {
        goto hide;
    }
    textureId = -1;
    {
        if (index == 0) {
            if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->isTrophyOwned(mUserNum, mCharID, mPeakNum,
                    mTrophyType) != 0) {
                textureId = mTextureIDs[0];
            }
        } else {
            int medal = getChallengeMedal(mUserNum,
                                  mCharID, mPeakNum,
                                  mTrophyType, index - 1);
            if (medal != kMEDAL_NONE) {
                textureId = mTextureIDs[medal + 1];
            }
        }
    }
    if (textureId < 0) {
    hide:
        mpBigIcon->setVisible(0);
    } else {
        mpBigIcon->setVisible(1);
        cUIIcon* icon = mpBigIcon;
        icon->mTextureID = textureId;
        icon->mpTextureElem = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateStats__18cFEStateTrophyRoomi);
#ifdef SKIP_ASM
/**
 * Shows the trophy room's stats text (+0x4C) for a challenge row, or hides it for row 0 (the trophy).
 *
 * Rows 1 and up fill it with setChallengeStats (mUserNum, character +0x50, peak +0x54, trophy +0x58, row - 1). Nothing
 * happens without the text.
 *
 * @param index  the selected row
 */
void cFEStateTrophyRoom::updateStats(int index)
{
    cUIText* widget = mpStats;
    if (widget != 0) {
        if (index == 0) {
            widget->setVisible(0);
        } else {
            widget->setVisible(1);
            setChallengeStats(mpStats, mUserNum,
                              mCharID, mPeakNum,
                              mTrophyType, index - 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadTextures__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
/**
 * Requests the trophy room's five images from the FE file cache.
 *
 * On the cache at RealFE + 0x1A70, bank +0x50 (the character), cFEBoltFileManager_requestFile (with 10, 1, 0) loads the trophy's image
 * (mpTextureFileName of cBERewardInterface::getTrophy for peak +0x54 and trophy +0x58) into slot index +0x74[0], and
 * the image of each of the trophy's four medals that has a name (cBERewardInterface::getMedal) into +0x74[1-4]. +0x5C
 * counts the requests. Called by the trophy room's constructor cFEStateTrophyRoom::cFEStateTrophyRoom.
 */
void cFEStateTrophyRoom::loadTextures()
{
    cBERewardInterface* pi = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    void* snd = SSXApp->RealFE->mBoltFileManager;
    mTextureFileIndex[0] = cFEBoltFileManager_requestFile(snd, mCharID,
        ((const tTrophyInfo*)pi->getTrophy(mPeakNum, mTrophyType))->mpTextureFileName, 10, 1, 0);
    mNumLoadingFiles = 1;
    for (int i = 0; i < 4; i++) {
        const char* name = ((const tMedalInfo*)pi->getMedal(mTrophyType, i))->mpTextureFileName;
        if (name != 0) {
            mTextureFileIndex[i + 1] = cFEBoltFileManager_requestFile(snd, mCharID, (void*)name, 10, 1, 0);
            mNumLoadingFiles++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateTexturesLoad__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
/**
 * Turns each finished trophy-room image load into a texture and redraws the big picture.
 *
 * For each of the five cache slots (+0x74) still pending whose file has loaded (cFEBoltFileManager::isFileLoaded on RealFE + 0x1A70, bank
 * +0x50) it creates the texture "trph" from the first shape of the shape file cFEBoltFileManager::getFileDataValue returns (tbl[0].offset)
 * through GrMan's vtable slot 46 (cPS2GraphicsMan::AddTexture in cPS2GraphicsMan_vtbl) into +0x60[i], releases the file
 * (cFEBoltFileManager::releaseFile), sets the slot to -1, decrements the pending count (+0x5C) and redraws the selected row's picture
 * (cFEStateTrophyRoom::updateBigArt with +0x9C). Called from cFEStateTrophyRoom::onUpdate.
 *
 */
void cFEStateTrophyRoom::updateTexturesLoad()
{
    cFEStateTrophyRoom* self = this;
    cFEBoltFileManager* mgr = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
    int i;
    for (i = 0; i < 5; i++) {
        if (self->mTextureFileIndex[i] >= 0 && mgr->isFileLoaded(self->mCharID, self->mTextureFileIndex[i]) != 0) {
            SHAPEFILE* fileData = (SHAPEFILE*)mgr->getFileDataValue(self->mCharID, self->mTextureFileIndex[i]);
            // ORIGINAL-PTR: a shape file's table holds each shape's byte offset from the start of the file
            // (a file blob)
            const SHAPE* shape = (const SHAPE*)((char*)fileData + fileData->tbl[0].offset);
            self->mTextureIDs[i] = GrMan->AddTexture(shape, "trph", 0, 1, -1);
            mgr->releaseFile(self->mCharID, self->mTextureFileIndex[i]);
            self->mTextureFileIndex[i] = -1;
            self->mNumLoadingFiles--;
            self->updateBigArt(self->mCurSelection);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeTextures__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
/**
 * Releases the trophy room's five images.
 *
 * Each texture (+0x60) is removed with GrMan's vtable slot 50 (cPS2GraphicsMan::RemoveTexture) and each cached file
 * (+0x74) released with cFEBoltFileManager::releaseFile (RealFE + 0x1A70, bank +0x50); both are set to -1. Called by
 * cFEStateTrophyRoom__cFEStateTrophyRoom.
 */
void cFEStateTrophyRoom::purgeTextures()
{
    cFEBoltFileManager* mgr = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
    int i;
    for (i = 0; i < 5; i++) {
        if (mTextureIDs[i] >= 0) {
            GrMan->RemoveTexture(mTextureIDs[i]);
        }
        mTextureIDs[i] = -1;
        if (mTextureFileIndex[i] >= 0) {
            mgr->releaseFile(mCharID, mTextureFileIndex[i]);
        }
        mTextureFileIndex[i] = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __19cFEStateRewardsRoomP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the rewards-room state for a user (allocated as "cFEStateRewardsRoom", 80 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, stores mHashName 46 and cFEStateRewardsRoom_vtbl,
 * sets mUserNum to @p idx and mCtrlBits to that user's controller bits (cFECustom::getPlayerCtrlMask on the engine's
 * front end), +0x4C to @p inStore (On Tour mInStore) and +0x48 to the user's character
 * (cBENewPlayerInterface::getPlayerCharID; On Tour mCharID).
 *
 * @param engine  the UI engine (only passed on to cUIState's constructor)
 * @param idx  the user number
 * @param inStore  the in-store flag; the front end's factories pass 1
 */
cFEStateRewardsRoom::cFEStateRewardsRoom(cUIEngine* engine, signed char idx, int inStore) : cFEState(engine)
{
    mHashName = 46;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mInStore = inStore;
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__19cFEStateRewardsRoom);
#ifdef SKIP_ASM
/**
 * Opens the rewards-room screen ("128rewardsroom") and switches the front-end sound-bank mode to 6.
 */
void cFEStateRewardsRoom::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("128rewardsroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(6);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__19cFEStateRewardsRoomP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void setRewardsWidgetText__19cFEStateRewardsRoomiP7cUIText(cFEStateRewardsRoom* self, int index, cUIText* text);

/**
 * Tags the rewards room's category buttons with their reward type and fills their text blocks.
 *
 * "poster", "trading cards", "art", "video", "toys" and "cheat character" get misc data 3 to 8 in that order;
 * the texts "txtmdl_0" to "txtmdl_5" are filled by cFEStateRewardsRoom::setRewardsWidgetText() (probably On Tour setRewardsWidgetText)
 * for types 5, 3, 7, 4, 8 and 6.
 *
 * @param w  the widget just created (its hash name is at +0x38)
 */
void cFEStateRewardsRoom::onWidgetCreate(cUIThing* w)
{
    int id = w->mHashName;
    if (id == GetHashValue32("art")) {
        w->mMiscData = 5;
    } else if (id == GetHashValue32("video")) {
        w->mMiscData = 6;
    } else if (id == GetHashValue32("poster")) {
        w->mMiscData = 3;
    } else if (id == GetHashValue32("toys")) {
        w->mMiscData = 7;
    } else if (id == GetHashValue32("trading cards")) {
        w->mMiscData = 4;
    } else if (id == GetHashValue32("cheat character")) {
        w->mMiscData = 8;
    } else if (id == GetHashValue32("txtmdl_0")) {
        setRewardsWidgetText(5, (cUIText*)w);
    } else if (id == GetHashValue32("txtmdl_1")) {
        setRewardsWidgetText(3, (cUIText*)w);
    } else if (id == GetHashValue32("txtmdl_2")) {
        setRewardsWidgetText(7, (cUIText*)w);
    } else if (id == GetHashValue32("txtmdl_3")) {
        setRewardsWidgetText(4, (cUIText*)w);
    } else if (id == GetHashValue32("txtmdl_4")) {
        setRewardsWidgetText(8, (cUIText*)w);
    } else if (id == GetHashValue32("txtmdl_5")) {
        setRewardsWidgetText(6, (cUIText*)w);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__19cFEStateRewardsRoomP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Opens the chosen reward category's screen on accept and goes back on back.
 *
 * kONNEXT pushes the custom interface's getNextState for the widget's misc data (the reward type) without a
 * null check; kONPREV pushes getPrevState's state when there is one.
 *
 * @param item  the widget that sent the event; nothing happens when null
 * @param msg  the widget event (5 accept, 6 back)
 */
void cFEStateRewardsRoom::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case 0:
        break;
    case cUIState::kONNEXT: {
        cUICustomInterface* obj = (cUICustomInterface*)((void*)mpEngine->mpCustom);
        void* nextState = obj->getNextState((cUIState*)this, item->mMiscData);
        mpEngine->mStateStack.push((cUIState*)nextState);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = (cUICustomInterface*)((void*)mpEngine->mpCustom);
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__19cFEStateRewardsRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the rewards-room menu's events: 0x100 for the option and misc buttons (8, 9), else 0x101.
 *
 * cUIMenu::onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param key  the menu event
 * @return 0x100 for events 8 and 9, otherwise 0x101
 */
int cFEStateRewardsRoom::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setRewardsWidgetText__19cFEStateRewardsRoomiP7cUIText);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Sets a rewards-room text to "<got> / <total>" for one kind of reward.
 *
 * The total comes from cBERewardInterface::getTotalNumRewards and the count that the user's character (+0x48) has from cBERewardInterface::getNumOwnedRewards, both on
 * reward interface 13.
 *
 * @param index  the reward kind
 * @param text  the text to set
 */
void cFEStateRewardsRoom::setRewardsWidgetText(int index, cUIText* text)
{
    char buf[256];
    cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    int total = iface->getTotalNumRewards(index);
    int got = iface->getNumOwnedRewards(mUserNum, mCharID, index);
    sprintf(buf, "%d / %d", got, total);
    text->setAsciiString(buf);
}
#endif
