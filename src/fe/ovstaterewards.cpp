#include "common.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "main/gamestate.h"
#include "ui/uiengine.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "ui/uistate.h"
#include "be/beintnewrace.h"
#include "fe/ovstateheat.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "online/lobbyman.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ui/uitext.h"
#include "util/locale.h"
#include "ui/uislider.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "pc_hook.h"
#include "be/beintbolt.h"
#include "be/beintcharacter.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "fe/festatecharequip.h"
#include "fe/ovstatemanager.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/ovstateprofile.h"
#include "ai/ai.h"

#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
struct cUIScreen;
extern "C" char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" void sprintf2(unsigned short* buf, unsigned short* fmt, ...);
extern "C" void cUIState_onGainFocus(void* self);
// Looks up a localized string by the hash of its key (SSXApp->FELocale's virtual slot 4).
static inline unsigned short* sendHash_1FD190(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

extern "C" unsigned short* getPeakChallengeEventName(int id);
struct cUIText;
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_onCreateScreen);
#ifdef SKIP_ASM
extern char str_up[];
extern char str_down[];

/**
 * Builds the rewards list overlay ("62reward_list" over "OV_darkblue") and sizes its menu to the rewards.
 *
 * Zeroes the reward count (mItemSize) and runs cOVState_REWARDS_checkRewardList(this, 0, -1), which probably counts
 * them into it. "Menu0000" loses its wrap flag (mAttr bit 0x80) and becomes scrollable when it has fewer rows than
 * rewards, else gets mDisableDirSound; the "up" / "down" arrows start hidden.
 */
void cOVState_REWARDS::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("62reward_list"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIEngine* engine2 = mpEngine;
    cUIScreen* bg = (cUIScreen*)engine2->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (bg != 0) {
        bg->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mItemSize = 0;
    checkRewardList(0, -1);
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu0000"));
    if (menu != 0) {
        menu->mAttr.mWrap = false;
        if (menu->mScrollItemNum < mItemSize) {
            menu->setScrollableMenu(mItemSize);
        } else {
            // mDisableDirSound (bit 3), set with a word read-modify-write as retail does
            *(int*)&menu->mAttrMenu |= 8;
        }
    }
    hideObjSafe(str_up);
    hideObjSafe(str_down);
}
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cOVState_REWARDS_updateMenu(cOVState_REWARDS* self, int a1);

/**
 * Runs the base UI-state focus handling, then refreshes the rewards menu.
 *
 * Calls cUIState_onGainFocus() and then cOVState_REWARDS_updateMenu(this, 0).
 */
void cOVState_REWARDS::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
    updateMenu(0);
}
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void cBERewardInterface_clearUserAwards(void* iface);

/**
 * On Cross, clears the player's new-award list and lets the overlay manager move on.
 *
 * Sets the pending overlay action cOVStateManager_mStatus to 1 (cOVStateManager_update then calls cOVStateManager_gotoNextOverlay, which probably
 * triggers the next end-of-event overlay) and calls cBERewardInterface_clearUserAwards() on the reward
 * interface (0xD).
 *
 * @param pWidget  the item; ignored when null
 * @param key  the widget event; only kONNEXT (Cross) acts
 */
void cOVState_REWARDS::onWidgetEvent(cUIThing* pWidget, unsigned int key)
{
    if (pWidget != 0) {
        if (key == cUIState::kONNEXT) {
            cOVStateManager_mStatus = 1;
            cBERewardInterface_clearUserAwards(((cBE*)cBE_getBE())->getInterface(13));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_onWidgetMenu);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the rewards menu's notifications: refills the rows on a scroll and picks the button feedback.
 *
 * kSCROLLUPDATE (scroll offset changed) refills the rows from @p index (cOVState_REWARDS_updateMenu). Triangle,
 * Square and Circle (kONPREVIOUS, kONOPTION, kONMISC) give 0; kSCROLLUP / kSCROLLDOWN give 0 with fewer than 10
 * rewards (+0x9C).
 *
 * @param id  the menu (On Tour pMenu); unused
 * @param event  the menu event (tUIMenuEvent: kSCROLLUP / kSCROLLDOWN scrolled, kSCROLLUPDATE offset changed,
 *               kSCROLLCHANGE selection changed, kONNEXT .. kONMISC buttons)
 * @param index  the new scroll offset for kSCROLLUP .. kSCROLLCHANGE
 * @return 1 for kSCROLLUPDATE, 0 as above, else 0x101 (animation and sound)
 */
int cOVState_REWARDS::onWidgetMenu(cUIMenu* id, unsigned int event, unsigned int index)
{
    switch (event) {
    case cUIMenu::kSCROLLUPDATE:
        updateMenu(index);
        return 1;
    case cUIMenu::kONPREVIOUS: case cUIMenu::kONOPTION: case cUIMenu::kONMISC:
        return 0;
    case cUIMenu::kSCROLLUP: case cUIMenu::kSCROLLDOWN:
        if (mItemSize < 10) {
            return 0;
        }
        /* fall through */
    case cUIMenu::kSCROLLCHANGE: case cUIMenu::kONNEXT:
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_checkRewardList);
#ifdef SKIP_ASM
#include "be/beintreward.h"
#include "be/beuserawards.h"
#include "be/berewarddb.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
extern "C" void strcpy1(unsigned short* dst, unsigned short* src);
extern "C" void usprintf(unsigned short* dst, const char* fmt, ...);
// The unit declares sprintf2 with a UTF-16 format; it takes an ASCII one ([O] sprintf(unsigned short*, const char*)).
extern void sprintf2_F7B8(unsigned short* dst, const char* fmt, ...) __asm__("sprintf2");
extern char* D_00441CE8[];  // the award types' heading string names, by type
extern char* D_00441C68[];  // the 32 award categories' string names

// The localized string of a string name (SSXApp->FELocale's getStringByHash, slot 4).
#define LOCALIZE_F7B8(name) SSXApp->FELocale->getStringByHash(GetHashValue32(name))

/**
 * Writes one row of the reward list into @p pText, or counts the rows.
 *
 * The rows, in order: the cash of the last event ("kT_CMNCashEarnedNum"), then for each of the 32 award categories
 * that gave something a heading and its awards: by type 0-7 the set bits of the award's mask (a type heading and the
 * reward's name; type 2, the peak passes, only the name), type 8 the cheat character, type 9 the bolt the character
 * got (board graphic or accessory, bolt flag 0x800). Categories 17-19 are headed "kT_REWPlatEarned" after a platinum
 * medal (mLastEventMedal 0).
 *
 * @param pText  receives the row's text (empty past the last row); not used when counting
 * @param index  the row, or -1 to store the number of rows in mItemSize
 */
void cOVState_REWARDS::checkRewardList(unsigned short* pText, int index)
{
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(0xD);
    cBEUserAwards* awards = (cBEUserAwards*)rewards->getUserAwards();
    cBERewardDB* rewardDB = cBERewardInterface::getDB();
    int heading = 0;        // the row of the current category's heading
    int row = 0;
    int wanted = index + 1;
    int bitIndex[10];
    unsigned short text[100];
    unsigned short name[100];
    unsigned short format[100];
#ifdef HOST
    int cash = rewards->mLastEventCashReward, hostMedal = rewards->mLastEventMedal, rider = 0;
    PC_HOOK(career_rewards_list, (void**)&awards, &cash, &hostMedal, &rider); // PC: an online career (pc/ctm)
#else
#define cash rewards->mLastEventCashReward
#define rider 0
#endif /* HOST */
    if (awards->getTotalNumAwards() != 0 || cash != 0) {
        memset(bitIndex, 0, sizeof(bitIndex));
        if (cash != 0) {
            row++;
            heading++;
            if (wanted == row) {
                strcpy1(text, LOCALIZE_F7B8("kT_CMNCashEarnedNum"));
                sprintf1(pText, text, (unsigned short*)getDollarString(cash));
                return;
            }
        }
        for (int category = 0; category < 32; category++) {
            row++;
            heading++;
            for (int type = 0; type < 10; type++) {
                int nAwards = awards->getNumAwards(category, type);
                if (type == 8) {
                    if (nAwards >= 10) {    // a cheat character's id
                        row++;
                        if (wanted == row) {
                            strcpy1(text, LOCALIZE_F7B8(D_00441CE8[type]));
                            sprintf1(name, text, rewardDB->getRewardName(type, nAwards - 10));
                            sprintf2_F7B8(pText, "      %s", name);
                            return;
                        }
                    }
                } else if (type == 9) {
                    if (nAwards > 0) {
                        row++;
                        if (wanted == row) {
                            int characterId = cBELibrary_getCharacterID(cBELibrary_getRiderIndex(rider));
                            int boltId = awards->mAwards.iCharBoltID;
                            cBEBoltDB* boltDB = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
                            int boltIndex = boltDB->findBoltIndex(characterId, boltId);
                            tBEBoltDef* bolt;
                            if (boltIndex < 0) {
                                bolt = 0;
                            } else {
                                bolt = &boltDB->mpCharBolts[boltIndex];
                            }
                            if (bolt->flags & 0x800) {
                                strcpy1(format, LOCALIZE_F7B8("kT_REWBoardGraphic"));
                            } else {
                                strcpy1(format, LOCALIZE_F7B8("kT_REWAccessory"));
                            }
                            usprintf(text, "      %s", format);
                            sprintf1(pText, text, bolt->name);
                            return;
                        }
                    }
                } else if (nAwards > 0) {
                    unsigned char* pBits = (unsigned char*)awards->getAwardBits(type);
                    while (nAwards > 0) {
                        if (awards->isBitSet(bitIndex[type], pBits)) {
                            nAwards--;
                            row++;
                            if (wanted == row) {
                                if (type != 2) {
                                    strcpy1(name, LOCALIZE_F7B8(D_00441CE8[type]));
                                    usprintf(text, "      %s", name);
                                    sprintf1(pText, text, rewardDB->getRewardName(type, bitIndex[type]));
                                } else {
                                    sprintf2_F7B8(pText, "      %s",
                                                  LOCALIZE_F7B8((char*)rewardDB->getRewardName(type, bitIndex[type])));
                                }
                                return;
                            }
                        }
                        bitIndex[type]++;
                    }
                }
            }
            if (heading != row) {
                if (heading == wanted) {
                    const char* kpFormatStr = "%s";
                    int medal = -1;
#ifdef HOST
                    medal = hostMedal;
#else
                    cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(0xD);
                    if (pRewardInt) {
                        medal = pRewardInt->mLastEventMedal;
                    }
#endif /* HOST */
                    if ((unsigned)(category - 17) < 3 && medal == 0) {
                        sprintf2_F7B8(pText, kpFormatStr, LOCALIZE_F7B8("kT_REWPlatEarned"));
                        return;
                    }
                    sprintf2_F7B8(pText, kpFormatStr, LOCALIZE_F7B8(D_00441C68[category]));
                    return;
                }
                heading = row;
            } else {
                heading--;
                row = heading;
            }
        }
    }
    if (index == -1) {
        mItemSize = heading;
    } else {
        sprintf2_F7B8(pText, "");
    }
#ifndef HOST
#undef cash
#undef rider
#endif /* HOST */
}
#undef LOCALIZE_F7B8
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_updateMenu);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct sName_1FFD08 {
    char c[2];
};
extern char str_0_b[];

/**
 * Fills the nine visible reward rows starting at reward @p base and shows the scroll arrows that apply.
 *
 * Rows "0".."8" get the text of reward base + i (cOVState_REWARDS_checkRewardList). With fewer than 10
 * rewards (mItemSize) every row is drawn in a fixed static colour (mStaticColour, slot 25) and made static (slot 8),
 * without a null check on the row. "up" is shown when @p base is not 0, "down" while rewards remain past base
 * + 9.
 *
 * @param base  index of the reward in the top row (On Tour offset)
 */
void cOVState_REWARDS::updateMenu(int base)
{
    sName_1FFD08 name = *(sName_1FFD08*)str_0_b;
    unsigned short text[200];
    int i;
    for (i = 0; i < 9; i++) {
        name.c[0] = '0' + i;
        checkRewardList(text, i + base);
        cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name.c));
        if (textObj != 0) {
            textObj->setUnicodeString(text);
        }
        if (mItemSize < 10) {
            tARGB color;
            color.A = 1.0f;
            color.R = 0.39607847f;
            color.G = 184.0f / 255.0f;
            color.B = 0.78823537f;
            textObj->mStaticColour = color;
            textObj->setUseStaticColour(1);
            textObj->setStatic(1);
        }
    }
    if (base == 0) {
        cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_up));
        if (textObj != 0) {
            textObj->setVisible(0);
        }
    } else {
        cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_up));
        if (textObj != 0) {
            textObj->setVisible(1);
        }
    }
    if (mItemSize <= base + 9) {
        cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_down));
        if (textObj != 0) {
            textObj->setVisible(0);
        }
    } else {
        cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_down));
        if (textObj != 0) {
            textObj->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstaterewards", cOVState_REWARDS_onGainTransition);
#ifdef SKIP_ASM
extern char str_pct_S_Jam[];
extern unsigned short str_pct_S_b[];

static inline unsigned short* lookupString_1FFF78(char* name)
{
    cFELocale* g = SSXApp->FELocale;
    return g->getStringByHash(GetHashValue32(name));
}

/**
 * Fills in the rewards overlay's event title and congratulation text the first time it is shown.
 *
 * Runs while mDoneTransition (+0x48) is 0, then sets it. "title_rewardlisting" names the event: the peak
 * event title (getPeakChallengeEventName) for the peak events (cGameEvent kGAMEEVENT_TIME_PEAK1 .. kGAMEEVENT_POINTS_PEAK3), "%S -
 * Jam" for kGAMEEVENT_RIVALPOINTS, else "%S - %s" with the location name and the mode label (cGameMode
 * kGAMEMODE_RACE / kGAMEMODE_TIMECHALLENGE race, then slopestyle, big air, pipe). "1text" gets
 * kT_OVRCMNCongratUser with the human rider's short name.
 *
 * @return always 0
 */
// Rewards overlay: fills in the event-result and reward texts the first time it is shown.
bool cOVState_REWARDS::onGainTransition(bool)
{
    if (mDoneTransition == 0) {
        unsigned short result[104];
        unsigned short fmt[0x10];
        unsigned short reward[104];
        unsigned short name[0x20];
        cBECharacterInterface* board = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        void* race = cBE::getBE()->getInterface(0);
        int mode = cBENewRaceInterface_newRace.cGameMode;
        int kind = cBENewRaceInterface_newRace.cGameEvent;
        switch (kind) {
        case kGAMEEVENT_TIME_PEAK1 ... kGAMEEVENT_POINTS_PEAK3:
            strcpy1(result, getPeakChallengeEventName(kind));
            break;
        case kGAMEEVENT_RIVALPOINTS:
            strcpy3(fmt, str_pct_S_Jam);
            sprintf1(result, fmt, cBENewRaceInterface_getLocationName1(race));
            break;
        default: {
            unsigned short* label = 0;
            switch (mode) {
            case kGAMEMODE_RACE:
            case kGAMEMODE_TIMECHALLENGE:
                label = lookupString_1FFF78("kT_cmnRaceCaps");
                break;
            case kGAMEMODE_SLOPESTYLE:
                label = lookupString_1FFF78("kT_cmnSlopeCaps");
                break;
            case kGAMEMODE_BIGAIR:
                label = lookupString_1FFF78("kT_cmnBigAirCaps");
                break;
            case kGAMEMODE_HALFPIPE:
                label = lookupString_1FFF78("kT_cmnPipeCaps");
                break;
            }
            strcpy3(fmt, "%S - %s");
            sprintf1(result, fmt, cBENewRaceInterface_getLocationName1(race), label);
            break;
        }
        }
        ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title_rewardlisting")))->setUnicodeString(result);
        int id = player->getHumanRider(false);
        cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("1text"));
        sprintf2(name, str_pct_S_b, (char*)board->getShortName(id));
        unsigned short* text = lookupString_1FFF78("kT_OVRCMNCongratUser");
        sprintf1(reward, text, name);
        obj->setUnicodeString(reward);
    }
    mDoneTransition = 1;
    return false;
}
#endif
