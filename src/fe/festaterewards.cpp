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
#include "util/string16.h"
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
// How many events a trophy asks for (at most five).
extern "C" int countPeakEvents(int peakNum, int trophyType)
{
    int numEvents = 0;
    for (int i = 0; i < 5; i++) {
        if (gMedalsInfo[peakNum][trophyType][i].event >= 0) {
            numEvents++;
        } else {
            break;
        }
    }
    return numEvents;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setChallengeName);
#ifdef SKIP_ASM
static inline unsigned short* getString(const char* name)
{
    return SSXApp->getFELocale()->getStringByHash(GetHashValue32(name));
}

// Names one of a trophy's challenges.
extern "C" void setChallengeName(cUIText* text, int peakNum, int trophyType, int challenge)
{
    if (trophyType == kTROPHY_EARNINGS) {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNEarnings"));
        return;
    }
    if (trophyType == kTROPHY_EXPLORE) {
        if (challenge == 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollectibles"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_TITLEBigChallenges"));
        }
        return;
    }
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int event = gMedalsInfo[peakNum][trophyType][challenge].event;
    int location = gMedalsInfo[peakNum][trophyType][challenge].location;
    if (event == kGAMEEVENT_RIVALTIME) {
        unsigned short name[200];
        unsigned short format[32];
        if (peakNum == kPEAK_1) {
            strcpy3(format, "Happiness %s");
        } else if (peakNum == kPEAK_2) {
            strcpy3(format, "Ruthless %s");
        } else if (peakNum == kPEAK_3) {
            strcpy3(format, "Throne %s");
        }
        sprintf1(name, format, getString("kT_cmnRaceCaps"));
        text->setUnicodeString(name);
    } else if (event == kGAMEEVENT_RIVALPOINTS) {
        if (peakNum == kPEAK_1) {
            text->setAsciiString("Happiness Jam");
        } else if (peakNum == kPEAK_2) {
            text->setAsciiString("Ruthless Jam");
        } else if (peakNum == kPEAK_3) {
            text->setAsciiString("Throne Jam");
        }
    } else if (event == kGAMEEVENT_TIME_PEAK1) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk1Race"));
    } else if (event == kGAMEEVENT_TIME_PEAK2) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk2Race"));
    } else if (event == kGAMEEVENT_TIME_PEAK3) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventAllPeakRace"));
    } else if (event == kGAMEEVENT_POINTS_PEAK1) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk1Jam"));
    } else if (event == kGAMEEVENT_POINTS_PEAK2) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventPk2Jam"));
    } else if (event == kGAMEEVENT_POINTS_PEAK3) {
        text->setUnicodeStringByID(GetHashValue32("kT_EventAllPeakJam"));
    } else {
        text->setAsciiString((const char*)race->getLocationName(location));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setChallengeStats);
#ifdef SKIP_ASM
static inline unsigned int divide(unsigned int a, unsigned int b)
{
    return a / b;
}

static inline unsigned int remainder(unsigned int a, unsigned int b)
{
    return a % b;
}

// How far a character is with one of a trophy's challenges. (From peak3project's fork.)
extern "C" void setChallengeStats(cUIText* text, int profileIndex, int characterID, int peakNum, int trophyType,
                                  int challenge)
{
    unsigned short message[100];
    char number[200];
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    if (trophyType == kTROPHY_EARNINGS) {
        int money = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))
                            ->getTotalMoneyEarned(profileIndex, characterID);
        unsigned short* format = getString("kT_CMNYouEarnedNum");
        sprintf2((unsigned short*)number, "%S", getDollarString(money));
        if (format != 0) {
            sprintf1(message, format, number);
            text->setUnicodeString(message);
        }
    } else if (trophyType == kTROPHY_EXPLORE) {
        cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
        if (challenge == 0) {
            int total = missions->getTotalCollectForPeak(peakNum);
            int current = missions->getCurrentCollectForPeak1(profileIndex, characterID, peakNum);
            unsigned short* format = getString("kT_CMNColllectNum");
            if (format != 0) {
                sprintf1(message, format, current, total);
                text->setUnicodeString(message);
            }
        } else {
            int total = missions->getNumberMissionsOnPeak(peakNum);
            int current = missions->getNumberCompletedMissionsOnPeakByChar(profileIndex, characterID, peakNum);
            unsigned short* format = getString("kT_CMNChalCompNum");
            if (format != 0) {
                sprintf1(message, format, current, total);
                text->setUnicodeString(message);
            }
        }
    } else if (trophyType == kTROPHY_RACE) {
        int location = gMedalsInfo[peakNum][trophyType][challenge].location;
        int event = gMedalsInfo[peakNum][trophyType][challenge].event;
        unsigned int time = rewards->getTrackHighScore(profileIndex, characterID, event, location);
        unsigned int minutes = divide(time, 60);
        unsigned int seconds = remainder(time, 60);
        sprintf(number, "%02.0f:%02.0f", (float)(int)minutes, (float)(int)seconds);
        unsigned short* format = getString("kT_OVRCMNYourBestTime");
        if (format != 0) {
            sprintf1(message, format, number);
            text->setUnicodeString(message);
        }
    } else if (trophyType == kTROPHY_FREESTYLE) {
        int location = gMedalsInfo[peakNum][trophyType][challenge].location;
        int event = gMedalsInfo[peakNum][trophyType][challenge].event;
        int score = rewards->getTrackHighScore(profileIndex, characterID, event, location);
        unsigned short* format = getString("kT_OVRCMNYourBestScore");
        if (format != 0) {
            sprintf1(message, format, score);
            text->setUnicodeString(message);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getChallengeMedal);
#ifdef SKIP_ASM
// The medal (eBEMedalID) a character has won in one of a trophy's challenges.
extern "C" int getChallengeMedal(int profileIndex, int characterID, int peakNum, int trophyType, int challenge)
{
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    if (trophyType == kTROPHY_EXPLORE) {
        if (challenge == 0) {
            return rewards->getCollectiblesMedal(profileIndex, characterID, peakNum);
        }
        return rewards->getBigChallengesMedal(profileIndex, characterID, peakNum);
    }
    int medal;
    if (trophyType != kTROPHY_EARNINGS) {
        int location = gMedalsInfo[peakNum][trophyType][challenge].location;
        int event = gMedalsInfo[peakNum][trophyType][challenge].event;
        medal = rewards->getTrackMedal(profileIndex, characterID, event, location);
    } else {
        medal = rewards->getEarningsMedal(profileIndex, characterID, peakNum);
    }
    return medal;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __25cFEStateRewardGalleryBaseP9cUIEngineScii);
#ifdef SKIP_ASM
// inStore: opened in a store, which sells rewards; else the gallery only shows them. (From peak3project's fork.)
cFEStateRewardGalleryBase::cFEStateRewardGalleryBase(cUIEngine* pEngine, signed char userNum, int inStore,
                                                     int rewardType)
    : cFEState(pEngine)
{
    mHashName = kFESTATE_REWARDGALLERY;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    mRewardType = rewardType;
    mMaxRewardRows = kNumRows;
    mMaxRewardColumns = kNumColumns;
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
    for (int i = 0; i < kNumRows; i++) {
        for (int j = 0; j < kNumColumns; j++) {
            mpIcons[i][j] = 0;
            mpIconBacks[i][j] = 0;
        }
    }
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    mCharID = player->getPlayerCharID(mUserNum);
    if (inStore != 0) {
        switch (player->getLastHub(cBELibrary_getRiderIndex(mUserNum))) {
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
    player->discard();
    mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))->getMoney(mUserNum, mCharID);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("129 rewardgallery"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    for (int i = 0; i < kMaxIcons; i++) {
        mIcons[i].mName[0] = 0;
        mIcons[i].mID = -1;
    }
    mNumIcons = 0;
    loadRewards();
    if (!isIconsLoaded()) {
        loadIcons();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__25cFEStateRewardGalleryBaseP8cUIState);
#ifdef SKIP_ASM
// Learns where the highlighter lies relative to a cell, and selects the first reward.
void cFEStateRewardGalleryBase::onGainFocus(cUIState*)
{
    t3Vector cellPos;
    t3Vector highlighterPos;
    cUIThing* widget = mpIcons[0][0];
    if (widget != 0) {
        widget->getAbsPosition(&cellPos);
        widget = mpHilighter;
        if (widget != 0) {
            widget->getAbsPosition(&highlighterPos);
            mVertHilighterOffset = highlighterPos.y - cellPos.y;
            mHorizHilighterOffset = highlighterPos.x - cellPos.x;
        }
    }
    mFirstVisibleRow = 0;
    if (isIconsLoaded() && isRewardsLoaded()) {
        if (mpSelected == 0) {
            mpSelected = mpIcons[0][0];
        }
        updateList();
        updateHelpText(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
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
static inline void playSound(cUISoundInterface* sound, int id)
{
    sound->playSound(id);
}

// Accept opens a reward the character has, or offers to sell one; the directions move the selection and wrap at the
// edges; the shoulder buttons turn a page.
bool cFEStateRewardGalleryBase::onInputBegin(cUIInput* pInput)
{
    cUISoundInterface* sound = mpEngine->getSoundInterface();
    if (pInput->isPrevious()) {
        playSound(sound, cUISoundInterface::kMenuCancel);
        for (int i = 0; i < kNumRows; i++) {
            for (int j = 0; j < kNumColumns; j++) {
                cUIIcon* icon = mpIcons[i][j];
                if (icon != 0) {
                    icon->setVisible(0);
                }
            }
        }
        mpScreen->playFrame(mpScreen->getFrameByLabel(GetHashValue32("TransitionOut")), 1);
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, mStoreNum >= 0);
        mpEngine->mStateStack.push(prevState);
        return true;
    }
    int oldCell = 0;
    if (mpSelected != 0) {
        oldCell = mpSelected->getMiscData();
    }
    int moved = 0;
    int row = oldCell / mMaxRewardColumns;
    int column = oldCell % mMaxRewardColumns;
    int firstRow = mFirstVisibleRow;
    if (pInput->isNext()) {
        int index = mFirstVisibleRow * mMaxRewardColumns + oldCell;
        if (mNumTotalRewards > 0) {
            if (isRewardOwned(index)) {
                if (mRewardType != kRewardCheatChar) {
                    playSound(sound, cUISoundInterface::kMenuSelect);
                    showReward(index);
                } else {
                    playSound(sound, cUISoundInterface::kMenuError);
                }
            } else {
                if (mStoreNum >= 0) {
                    const void* reward = getReward(index);
                    int storeNum = mStoreNum;
                    if (storeNum == getRewardStoreNum(reward) && getRewardCost(reward) <= mMoney) {
                        playSound(sound, cUISoundInterface::kMenuSelect);
                        showBuyPopup(index);
                    } else {
                        playSound(sound, cUISoundInterface::kMenuError);
                    }
                } else {
                    playSound(sound, cUISoundInterface::kMenuError);
                }
            }
            return true;
        }
        playSound(sound, cUISoundInterface::kMenuError);
        return true;
    } else {
        if (pInput->isLeft()) {
            column--;
            if (column < 0)
                column = mMaxRewardColumns - 1;
            moved = 1;
        } else if (pInput->isRight()) {
            column++;
            if (column >= mMaxRewardColumns
                || (mFirstVisibleRow + row) * mMaxRewardColumns + column >= mNumTotalRewards)
                column = 0;
            moved = 1;
        } else if (pInput->isUp()) {
            row--;
            if (row < 0)
                row = mMaxRewardRows - 1;
            moved = 1;
        } else if (pInput->isDown()) {
            row++;
            if (row >= mMaxRewardRows || mNumRows < mFirstVisibleRow + row)
                row = 0;
            moved = 1;
        } else if (pInput->isLShift1()) {
            firstRow -= mMaxRewardRows;
            if (firstRow < 0)
                firstRow = (mNumRows - 1) / mMaxRewardRows * mMaxRewardRows;
            moved = 1;
        } else if (pInput->isRShift1()) {
            moved = 1;
            firstRow += mMaxRewardRows;
            if (firstRow >= mNumRows)
                firstRow = 0;
        }
        if (moved) {
            int cell = row * mMaxRewardColumns + column;
            int index = cell + firstRow * mMaxRewardColumns;
            if (index >= mNumTotalRewards)
                index = mNumTotalRewards - 1;
            cell = index - firstRow * mMaxRewardColumns;
            if (oldCell != cell || firstRow != mFirstVisibleRow) {
                mFirstVisibleRow = firstRow;
                mpSelected = mpIcons[cell / mMaxRewardColumns][cell % mMaxRewardColumns];
                updateList();
                updateHelpText(index);
                if (pInput->isUp() || pInput->isDown()) {
                    playSound(sound, cUISoundInterface::kMenuNavVertical);
                } else {
                    playSound(sound, cUISoundInterface::kMenuNavHorizontal);
                }
                return true;
            }
            playSound(sound, cUISoundInterface::kMenuError);
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__25cFEStateRewardGalleryBaseP8cUIThing);
#ifdef SKIP_ASM
// (Through this inline: called directly, the compiler keeps the grid's addresses differently.)
static inline void show(cUIThing* widget, int visible)
{
    widget->setVisible(visible);
}

// Keeps the screen's widgets as they are made, and gives them the texts of this kind of reward.
void cFEStateRewardGalleryBase::onWidgetCreate(cUIThing* pWidget)
{
    char number[16];
    int name = pWidget->getHashName();

    if (name == GetHashValue32("helptext")) {
        mpHelpText = (cUIText*)pWidget;
        show(pWidget, 0);
    } else if (name == GetHashValue32("arrow_up")) {
        mpArrowUp = (cUIIcon*)pWidget;
    } else if (name == GetHashValue32("arrow_down")) {
        mpArrowDown = (cUIIcon*)pWidget;
    } else if (name == GetHashValue32("orange select bar")) {
        mpHilighter = pWidget;
        show(pWidget, 0);
    } else if (name == GetHashValue32("max_rewards")) {
        mpTotalRewards = (cUIText*)pWidget;
        sprintf(number, "%d", mNumTotalRewards);
        mpTotalRewards->setAsciiString(number);
    } else if (name == GetHashValue32("num_rewards")) {
        mpNumRewards = (cUIText*)pWidget;
        sprintf(number, "%d", mNumUnlockedRewards);
        mpNumRewards->setAsciiString(number);
    } else if (name == GetHashValue32("slash")) {
        ((cUIText*)pWidget)->setAsciiString("/");
    } else if (name == GetHashValue32("Menu0000")) {
        mpMenu = pWidget;
    } else if (name == GetHashValue32("Poster icon")) {
        switch (mRewardType) {
        case kRewardPoster:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("poster icon")));
            break;
        case kRewardCard:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("trading card icon")));
            break;
        case kRewardArt:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("art icon")));
            break;
        case kRewardVideo:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("video icon")));
            break;
        case kRewardToy:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("toys icon")));
            break;
        }
    } else if (name == GetHashValue32("screentitle")) {
        switch (mRewardType) {
        case kRewardPoster:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPosters"));
            break;
        case kRewardCard:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTradeCard"));
            break;
        case kRewardArt:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNArt"));
            break;
        case kRewardVideo:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNVideos"));
            break;
        case kRewardToy:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNToys"));
            break;
        case kRewardCheatChar:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_TITLECheatCharacter"));
            break;
        }
    } else if (name == GetHashValue32("Page of text")) {
        mpPageNumberText = (cUIText*)pWidget;
        ((cUIText*)pWidget)->setAsciiString("");
    } else if (name == GetHashValue32("reward name colon")) {
        if (mRewardType == kRewardPoster)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPosterColon"));
        else if (mRewardType == kRewardCard)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCardColon"));
        else if (mRewardType == kRewardArt)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNArtColon"));
        else if (mRewardType == kRewardVideo)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNVideoColon"));
        else if (mRewardType == kRewardToy)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNToyColon"));
        else if (mRewardType == kRewardCheatChar)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCheatCharColon"));
    } else if (name == GetHashValue32("reward name")) {
        mpRewardNameText = (cUIText*)pWidget;
        ((cUIText*)pWidget)->setAsciiString("");
    } else if (name == GetHashValue32("reward cost")) {
        mpRewardCostText = (cUIText*)pWidget;
        ((cUIText*)pWidget)->setAsciiString("");
    } else if (name == GetHashValue32("you have amount")) {
        mpAvailableCashText = (cUIText*)pWidget;
        updateAvailableCash();
    } else {
        for (int row = 0; row < mMaxRewardRows; row++) {
            for (int column = 0; column < mMaxRewardColumns; column++) {
                if (name == GetHashValue32(iconWidgetNameTable[row][column])) {
                    pWidget->setMiscData(row * mMaxRewardColumns + column);
                    show(pWidget, 0);
                    mpIcons[row][column] = (cUIIcon*)pWidget;
                } else if (name == GetHashValue32(iconBackWidgetNameTable[row][column])) {
                    mpIconBacks[row][column] = pWidget;
                    show(pWidget, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onPopupEvent__25cFEStateRewardGalleryBaseP8cUIStateUi);
#ifdef SKIP_ASM
// This screen hides behind any popup but the buy popup, whose "yes" buys the reward.
void cFEStateRewardGalleryBase::onPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case kONPOPUPCREATE:
        if (popup->getHashName() != cUIStateBuyPopup::kStateID) {
            setVisible(false);
        }
        break;
    case kONPOPUPDESTROY:
        if (!isVisible()) {
            setVisible(true);
        }
        if (popup->getHashName() == cUIStateBuyPopup::kStateID && ((cUIStateBuyPopup*)popup)->mbAccept != 0) {
            buyReward(mFirstVisibleRow * mMaxRewardColumns + mpSelected->getMiscData());
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", cFEStateRewardGalleryBase_getIconID);
#ifdef SKIP_ASM
int cFEStateRewardGalleryBase::getIconID(const char* name)
{
    for (int i = 0; i < mNumIcons; i++) {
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
void cFEStateRewardGalleryBase::loadIcons()
{
    cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
    if (getIconsFileName() != 0) {
        mIconsFileIndex = files->requestFile(mCharID, getIconsFileName(), kBoltFileType_Picture, 1, 0);
        mLoadingState = (mLoadingState & ~kIconsLoaded) | kIconsLoading;
    } else {
        mLoadingState = (mLoadingState | kIconsLoaded) & ~kIconsLoading;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateIconsLoad__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::updateIconsLoad()
{
    if (!isIconsLoaded()) {
        cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
        if (files->isFileLoaded(mCharID, mIconsFileIndex)) {
            allocIcons((SHAPEFILE*)files->getFileDataValue(mCharID, mIconsFileIndex));
            files->releaseFile(mCharID, mIconsFileIndex);
            mIconsFileIndex = -1;
            mLoadingState = (mLoadingState & ~kIconsLoading) | kIconsLoaded;
            if (isRewardsLoaded()) {
                mpSelected = mpIcons[0][0];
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
// Makes a texture of each picture in the file. Retail does not check that there are at most kMaxIcons.
void cFEStateRewardGalleryBase::allocIcons(SHAPEFILE* pFile)
{
    if (pFile == 0) {
        mNumIcons = 0;
        return;
    }
    mNumIcons = pFile->num;
    for (int i = 0; i < mNumIcons; i++) {
        SHAPE_name(pFile, i, mIcons[i].mName);
        mIcons[i].mName[4] = 0;
        mIcons[i].mID = GrMan->AddTexture(INLINESHAPE_pointer(pFile, i), mIcons[i].mName, 0, 1, -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeIcons__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::purgeIcons()
{
    for (int i = 0; i < mNumIcons; i++) {
        if (mIcons[i].mID >= 0) {
            GrMan->RemoveTexture(mIcons[i].mID);
        }
        mIcons[i].mID = -1;
        mIcons[i].mName[0] = 0;
    }
    if (mIconsFileIndex >= 0) {
        SSXApp->RealFE->getBoltFileManager()->releaseFile(mCharID, mIconsFileIndex);
        mIconsFileIndex = -1;
    }
    mLoadingState &= ~kIconsLoaded;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadRewards__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::loadRewards()
{
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    if (!rewards->isRewardsLoaded()) {
        mLoadingState = (mLoadingState & ~kRewardsLoaded) | kRewardsLoading;
        rewards->loadRewards();
    } else {
        mLoadingState = (mLoadingState & ~kRewardsLoading) | kRewardsLoaded;
        allocRewards();
        mNumRows = (mNumTotalRewards + mMaxRewardColumns - 1) / mMaxRewardColumns;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateRewardsLoad__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::updateRewardsLoad()
{
    if (!isRewardsLoaded()) {
        if (((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->isRewardsLoaded()) {
            mLoadingState = (mLoadingState & ~kRewardsLoading) | kRewardsLoaded;
            allocRewards();
            mNumRows = (mNumTotalRewards + mMaxRewardColumns - 1) / mMaxRewardColumns;
            if (isIconsLoaded()) {
                mpSelected = mpIcons[0][0];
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
void cFEStateRewardGalleryBase::buyReward(int rIndex)
{
    ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))
        ->buyReward(mUserNum, mCharID, mRewardType, rIndex, 1);
    mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))->getMoney(mUserNum, mCharID);
    updateRewardInfo();
    updateHelpText(rIndex);
    updateAvailableCash();
    updateHighlither();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", showReward__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::showReward(int rIndex)
{
    cUIState* viewer = 0;
    const void* reward = getReward(rIndex);
    switch (mRewardType) {
    case kRewardPoster:
    case kRewardCard:
    case kRewardArt:
    case kRewardToy:
        viewer = new ("cFEStatePreviewReward", 0, 0) cFEStatePreviewReward(mpEngine, this, mUserNum);
        ((cFEStatePreviewReward*)viewer)->setReward(mRewardType, (void*)reward);
        break;
    case kRewardVideo:
        viewer = new ("cFEStateVideoPlayer", 0, 0) cFEStateVideoPlayer(mpEngine, this, mUserNum);
        ((cFEStateVideoPlayer*)viewer)->setVideoSourceFiles(((const tVideoInfo*)reward)->mpVideoFileName, 0);
        break;
    }
    if (viewer != 0) {
        mpEngine->mStateStack.pushPopup(viewer);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", showBuyPopup__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::showBuyPopup(int rIndex)
{
    const void* reward = getReward(rIndex);
    cUIStateBuyPopup* popup = new ("cUIStateBuyPopup", 0, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
    const char* name = getRewardName(reward);
    int cost = getRewardCost(reward);
    popup->mInfo.initBuyReward(mRewardType, name, cost, mMoney);
    mpEngine->mStateStack.pushPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", isRewardOwned__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
bool cFEStateRewardGalleryBase::isRewardOwned(int rIndex)
{
    return ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->isRewardOwned1(
        mUserNum, mCharID, mRewardType, rIndex);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateHelpText__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
// What the player can do with the reward: look at it, buy it, save up for it, or where it is sold.
void cFEStateRewardGalleryBase::updateHelpText(int rIndex)
{
    if (mpHelpText == 0)
        return;
    mpHelpText->setVisible(0);
    const void* reward = getReward(rIndex);
    if (reward == 0)
        return;
    int storeNum = getRewardStoreNum(reward);
    mpHelpText->setVisible(1);
    if (mRewardType == kRewardCheatChar) {
        if (isRewardOwned(rIndex)) {
            setHelpText("kT_129HELPSelectCheatChar");
        } else if (storeNum < 0) {
            setHelpText(((const tCheatCharInfo*)reward)->mpHelpStringID);
        } else {
            if (mStoreNum >= 0) {
                if (storeNum != mStoreNum) {
                    if (storeNum == 1)
                        setHelpText("kT_129HELPBuyInPeak1");
                    else if (storeNum == 2)
                        setHelpText("kT_129HELPBuyInPeak2");
                    else
                        setHelpText("kT_129HELPBuyInPeak3");
                } else {
                    if (mMoney < getRewardCost(reward))
                        setHelpText("kT_129HELPSaveCashItem");
                    else
                        setHelpText("kT_129HELPBuyItem");
                }
            } else {
                setHelpText("kT_129HELPBuyInCTM");
            }
        }
    } else {
        if (isRewardOwned(rIndex)) {
            setHelpText("kT_129HELPViewItem");
        } else {
            if (mStoreNum >= 0) {
                if (storeNum != mStoreNum) {
                    if (storeNum == 1)
                        setHelpText("kT_129HELPBuyInPeak1");
                    else if (storeNum == 2)
                        setHelpText("kT_129HELPBuyInPeak2");
                    else
                        setHelpText("kT_129HELPBuyInPeak3");
                } else {
                    if (mMoney < getRewardCost(reward))
                        setHelpText("kT_129HELPSaveCashItem");
                    else
                        setHelpText("kT_129HELPBuyItem");
                }
            } else {
                setHelpText("kT_129HELPBuyInCTM");
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateRow__25cFEStateRewardGalleryBasei);
#ifdef SKIP_ASM
// A reward the character has shows its picture; another one a dollar sign when this store sells it, else a question
// mark.
void cFEStateRewardGalleryBase::updateRow(int rowNum)
{
    int index = (mFirstVisibleRow + rowNum) * mMaxRewardColumns;
    for (int column = 0; column < mMaxRewardColumns; column++, index++) {
        if (index < mNumTotalRewards) {
            show(mpIcons[rowNum][column], 1);
            mpIconBacks[rowNum][column]->setVisible(1);
            if (isRewardOwned(index)) {
                int iconID = getIconID(index);
                if (iconID >= 0) {
                    mpIcons[rowNum][column]->setTexture(iconID);
                } else {
                    const cTextureElement* element = getTextureElement(index);
                    if (element != 0) {
                        mpIcons[rowNum][column]->setElement(element);
                    }
                }
            } else {
                const void* reward = getReward(index);
                const cTextureElement* element;
                if (mStoreNum >= 0 && getRewardStoreNum(reward) == mStoreNum) {
                    element = getEngine()->getElement(GetHashValue32("dollar sign"));
                } else {
                    element = getEngine()->getElement(GetHashValue32("questmark"));
                }
                mpIcons[rowNum][column]->setElement(element);
            }
            mpIcons[rowNum][column]->setColour(*(const tARGB*)gFadedColour);
        } else {
            show(mpIcons[rowNum][column], 0);
            mpIconBacks[rowNum][column]->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateList__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::updateList()
{
    for (int i = 0; i < mMaxRewardRows; i++) {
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
void cFEStateRewardGalleryBase::updatePageNumber()
{
    if (mpPageNumberText == 0)
        return;
    cUILocaleInterface* locale = mpScreen->mpState->mpEngine->mpLocaleInterface;
    if (locale != 0) {
        unsigned short* format = locale->getStringByHash(GetHashValue32("kT_OVRCMNPageOf"));
        if (format != 0) {
            unsigned short pageText[100];
            int rowsPerPage = mMaxRewardRows;
            int numPages = (mNumRows + rowsPerPage - 1) / rowsPerPage;
            sprintf1(pageText, format, (mFirstVisibleRow + rowsPerPage - 1) / rowsPerPage + 1, numPages);
            mpPageNumberText->setUnicodeString(pageText);
            cUIThing* button = mpScreen->getObjectByHashName(GetHashValue32("R1_ps2"));
            if (button != 0) {
                button->setVisible(numPages > 1);
            }
            button = mpScreen->getObjectByHashName(GetHashValue32("L1_ps2"));
            if (button != 0) {
                button->setVisible(numPages > 1);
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
void cFEStateRewardGalleryBase::updateRewardInfo()
{
    if (mpSelected == 0) {
        if (mpRewardNameText != 0)
            mpRewardNameText->setAsciiString("");
        if (mpRewardCostText != 0)
            mpRewardCostText->setAsciiString("");
        return;
    }
    int index = mFirstVisibleRow * mMaxRewardColumns + mpSelected->getMiscData();
    const void* reward = getReward(index);
    if (mpRewardNameText != 0) {
        mpRewardNameText->setAsciiString(getRewardName(reward));
    }
    if (mpRewardCostText != 0) {
        int cost = getRewardCost(reward);
        if (cost > 0) {
            if (!isRewardOwned(index)) {
                mpRewardCostText->setAsciiString(getDollarString(cost));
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
// Retail fills the two texts the other way round here than in onWidgetCreate.
void cFEStateRewardGalleryBase::updateCounter()
{
    char number[32];
    if (mpTotalRewards != 0) {
        sprintf(number, "%d", mNumUnlockedRewards);
        mpTotalRewards->setAsciiString(number);
    }
    if (mpNumRewards != 0) {
        sprintf(number, "%d", mNumTotalRewards);
        mpNumRewards->setAsciiString(number);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateHighlither__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
// Moves the highlighter to the selected cell and shows that reward in full colour.
void cFEStateRewardGalleryBase::updateHighlither()
{
    if (mpHilighter != 0) {
        if (mpSelected != 0) {
            t3Vector cellPos;
            t3Vector highlighterPos;
            mpSelected->getAbsPosition(&cellPos);
            mpHilighter->getAbsPosition(&highlighterPos);
            highlighterPos.y = cellPos.y + mVertHilighterOffset;
            highlighterPos.x = cellPos.x + mHorizHilighterOffset;
            mpHilighter->setPosition(highlighterPos);
            mpHilighter->setVisible(1);
        } else {
            mpHilighter->setVisible(0);
        }
    }
    if (mpSelected == 0)
        return;
    int index = mFirstVisibleRow * mMaxRewardColumns + mpSelected->getMiscData();
    if (isRewardOwned(index)) {
        int iconID = getIconID(index);
        if (iconID < 0) {
            const cTextureElement* element = getTextureElement(index);
            mpSelected->setElement(element);
        } else {
            mpSelected->setTexture(iconID);
        }
    }
    mpSelected->setColour(*(const tARGB*)gSolidColour);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateArrows__25cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
void cFEStateRewardGalleryBase::updateArrows()
{
    if (mpArrowUp != 0) {
        mpArrowUp->setVisible(mFirstVisibleRow > 0);
    }
    if (mpArrowDown != 0) {
        mpArrowDown->setVisible(mFirstVisibleRow + mMaxRewardRows < mNumRows);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __28cFEStateRewardGalleryPostersP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardGalleryPosters::cFEStateRewardGalleryPosters(cUIEngine* pEngine, signed char userNum, int inStore)
    : cFEStateRewardGalleryBase(pEngine, userNum, inStore, kRewardPoster)
{
    mNumTotalRewards = 0;
    mpDBPosters = 0;
    for (int i = kMaxPosters - 1; i >= 0; i--) {
        mpPosters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
const char* cFEStateRewardGalleryPosters::getIconsFileName()
{
    return "data/char/rwrdps2.big|poster_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__28cFEStateRewardGalleryPostersi);
#ifdef SKIP_ASM
int cFEStateRewardGalleryPosters::getIconID(int index)
{
    char name[5];
    strncpy(name, mpPosters[index]->mpIconName, 4);
    name[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(name);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
void cFEStateRewardGalleryPosters::allocRewards()
{
    int numRewards = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTotalNumPosters();
    mNumTotalRewards = 0;
    mpDBPosters = cBERewardInterface::getDB()->mpPosters;
    for (int i = 0; i < numRewards; i++) {
        mpPosters[mNumTotalRewards++] = &mpDBPosters[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
void cFEStateRewardGalleryPosters::purgeRewards()
{
    mNumTotalRewards = 0;
    mpDBPosters = 0;
    for (int i = kMaxPosters - 1; i >= 0; i--) {
        mpPosters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __33cFEStateRewardGalleryTradingCardsP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardGalleryTradingCards::cFEStateRewardGalleryTradingCards(cUIEngine* pEngine, signed char userNum,
                                                                     int inStore)
    : cFEStateRewardGalleryBase(pEngine, userNum, inStore, kRewardCard)
{
    mpDBTradingCards = 0;
    for (int i = kMaxTradingCards - 1; i >= 0; i--) {
        mpTradingCards[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
const char* cFEStateRewardGalleryTradingCards::getIconsFileName()
{
    return "data/char/rwrdps2.big|tradingcard_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__33cFEStateRewardGalleryTradingCardsi);
#ifdef SKIP_ASM
int cFEStateRewardGalleryTradingCards::getIconID(int index)
{
    char name[5];
    strncpy(name, mpTradingCards[index]->mpIconName, 4);
    name[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(name);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
void cFEStateRewardGalleryTradingCards::allocRewards()
{
    int numRewards = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTotalNumTradingCards();
    mNumTotalRewards = 0;
    mpDBTradingCards = cBERewardInterface::getDB()->mpTradingCards;
    for (int i = 0; i < numRewards; i++) {
        mpTradingCards[mNumTotalRewards++] = &mpDBTradingCards[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
void cFEStateRewardGalleryTradingCards::purgeRewards()
{
    mNumTotalRewards = 0;
    mpDBTradingCards = 0;
    for (int i = kMaxTradingCards - 1; i >= 0; i--) {
        mpTradingCards[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __32cFEStateRewardGalleryConceptArtsP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardGalleryConceptArts::cFEStateRewardGalleryConceptArts(cUIEngine* pEngine, signed char userNum, int inStore)
    : cFEStateRewardGalleryBase(pEngine, userNum, inStore, kRewardArt)
{
    mpDBConceptArts = 0;
    for (int i = kMaxConceptArts - 1; i >= 0; i--) {
        mpConceptArts[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
const char* cFEStateRewardGalleryConceptArts::getIconsFileName()
{
    return "data/char/rwrdps2.big|gallery_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__32cFEStateRewardGalleryConceptArtsi);
#ifdef SKIP_ASM
int cFEStateRewardGalleryConceptArts::getIconID(int index)
{
    char name[5];
    strncpy(name, mpConceptArts[index]->mpIconName, 4);
    name[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(name);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
void cFEStateRewardGalleryConceptArts::allocRewards()
{
    int numRewards = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTotalNumConceptArts();
    mNumTotalRewards = 0;
    mpDBConceptArts = cBERewardInterface::getDB()->mpConceptArts;
    for (int i = 0; i < numRewards; i++) {
        mpConceptArts[mNumTotalRewards++] = &mpDBConceptArts[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
void cFEStateRewardGalleryConceptArts::purgeRewards()
{
    mNumTotalRewards = 0;
    mpDBConceptArts = 0;
    for (int i = kMaxConceptArts - 1; i >= 0; i--) {
        mpConceptArts[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __27cFEStateRewardGalleryVideosP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardGalleryVideos::cFEStateRewardGalleryVideos(cUIEngine* pEngine, signed char userNum, int inStore)
    : cFEStateRewardGalleryBase(pEngine, userNum, inStore, kRewardVideo)
{
    mpDBVideos = 0;
    for (int i = kMaxVideos - 1; i >= 0; i--) {
        mpVideos[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
const char* cFEStateRewardGalleryVideos::getIconsFileName()
{
    return "data/char/rwrdps2.big|video_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__27cFEStateRewardGalleryVideosi);
#ifdef SKIP_ASM
int cFEStateRewardGalleryVideos::getIconID(int index)
{
    char name[5];
    strncpy(name, mpVideos[index]->mpIconName, 4);
    name[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(name);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
void cFEStateRewardGalleryVideos::allocRewards()
{
    int numRewards = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTotalNumVideos();
    mNumTotalRewards = 0;
    mpDBVideos = cBERewardInterface::getDB()->mpVideos;
    for (int i = 0; i < numRewards; i++) {
        mpVideos[mNumTotalRewards++] = &mpDBVideos[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
void cFEStateRewardGalleryVideos::purgeRewards()
{
    mNumTotalRewards = 0;
    mpDBVideos = 0;
    for (int i = kMaxVideos - 1; i >= 0; i--) {
        mpVideos[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __25cFEStateRewardGalleryToysP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardGalleryToys::cFEStateRewardGalleryToys(cUIEngine* pEngine, signed char userNum, int inStore)
    : cFEStateRewardGalleryBase(pEngine, userNum, inStore, kRewardToy)
{
    mpDBToys = 0;
    for (int i = kMaxToys - 1; i >= 0; i--) {
        mpToys[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getIconsFileName__25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
const char* cFEStateRewardGalleryToys::getIconsFileName()
{
    return "data/char/rwrdps2.big|toy_icon.ssh";
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festaterewards", getIconID__25cFEStateRewardGalleryToysi);
#ifdef SKIP_ASM
int cFEStateRewardGalleryToys::getIconID(int index)
{
    char name[5];
    strncpy(name, mpToys[index]->mpIconName, 4);
    name[4] = 0;
    return cFEStateRewardGalleryBase::getIconID(name);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
void cFEStateRewardGalleryToys::allocRewards()
{
    int numRewards = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTotalNumToys();
    mNumTotalRewards = 0;
    mpDBToys = cBERewardInterface::getDB()->mpToys;
    for (int i = 0; i < numRewards; i++) {
        mpToys[mNumTotalRewards++] = &mpDBToys[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
void cFEStateRewardGalleryToys::purgeRewards()
{
    mNumTotalRewards = 0;
    mpDBToys = 0;
    for (int i = kMaxToys - 1; i >= 0; i--) {
        mpToys[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __31cFEStateRewardGalleryCheatCharsP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardGalleryCheatChars::cFEStateRewardGalleryCheatChars(cUIEngine* pEngine, signed char userNum, int inStore)
    : cFEStateRewardGalleryBase(pEngine, userNum, inStore, kRewardCheatChar)
{
    mpDBCheatChars = 0;
    for (int i = kMaxCheatChars - 1; i >= 0; i--) {
        mpCheatChars[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", allocRewards__31cFEStateRewardGalleryCheatChars);
#ifdef SKIP_ASM
void cFEStateRewardGalleryCheatChars::allocRewards()
{
    int numRewards = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTotalNumCheatChars();
    mNumTotalRewards = 0;
    mpDBCheatChars = cBERewardInterface::getDB()->mpCheatChars;
    for (int i = 0; i < numRewards; i++) {
        mpCheatChars[mNumTotalRewards++] = &mpDBCheatChars[i];
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeRewards__31cFEStateRewardGalleryCheatChars);
#ifdef SKIP_ASM
void cFEStateRewardGalleryCheatChars::purgeRewards()
{
    mNumTotalRewards = 0;
    mpDBCheatChars = 0;
    for (int i = kMaxCheatChars - 1; i >= 0; i--) {
        mpCheatChars[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", getTextureElement__31cFEStateRewardGalleryCheatCharsi);
#ifdef SKIP_ASM
// Cheat characters have no icon file: their pictures are in the UI file.
const cTextureElement* cFEStateRewardGalleryCheatChars::getTextureElement(int index)
{
    return getEngine()->getElement(GetHashValue32(mpCheatChars[index]->mpIconName));
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __21cFEStatePreviewRewardP9cUIEngineP8cUIStateSc);
#ifdef SKIP_ASM
cFEStatePreviewReward::cFEStatePreviewReward(cUIEngine* pEngine, cUIState* pParentState, signed char userNum)
    : cFEState(pEngine, pParentState)
{
    mHashName = kFESTATE_PREVIEWREWARD;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    for (int i = 0; i < kNumOrientations; i++) {
        mpIcon[i] = 0;
        mpGroup[i] = 0;
    }
    mpReward = 0;
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getPlayerCharID(mUserNum);
    mRewardType = -1;
    mTextureFileIndex = -1;
    mTextureID = -1;
    mOrientation = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", _$_21cFEStatePreviewReward);
#ifdef SKIP_ASM
cFEStatePreviewReward::~cFEStatePreviewReward()
{
    if (mTextureID >= 0) {
        GrMan->RemoveTexture(mTextureID);
    }
    if (mTextureFileIndex >= 0) {
        SSXApp->RealFE->getBoltFileManager()->releaseFile(mCharID, mTextureFileIndex);
    }
    mTextureFileIndex = -1;
    mTextureID = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__21cFEStatePreviewReward);
#ifdef SKIP_ASM
void cFEStatePreviewReward::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("130rewardposter"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (menu != 0) {
        menu->setDisableDirSound(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__21cFEStatePreviewRewardP8cUIThing);
#ifdef SKIP_ASM
void cFEStatePreviewReward::onWidgetCreate(cUIThing* pWidget)
{
    if (pWidget == 0)
        return;

    int name = pWidget->getHashName();
    if (name == GetHashValue32("Poster icon")) {
        switch (mRewardType) {
        case kRewardPoster:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("poster icon")));
            break;
        case kRewardCard:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("trading card icon")));
            break;
        case kRewardArt:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("art icon")));
            break;
        case kRewardToy:
            ((cUIIcon*)pWidget)->setElement(getEngine()->getElement(GetHashValue32("toys icon")));
            break;
        }
    } else if (name == GetHashValue32("screentitle")) {
        switch (mRewardType) {
        case kRewardPoster:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPosters"));
            break;
        case kRewardCard:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTradeCard"));
            break;
        case kRewardArt:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNArt"));
            break;
        case kRewardVideo:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNVideo"));
            break;
        case kRewardToy:
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNToys"));
            break;
        }
    } else if (name == GetHashValue32("reward name")) {
        switch (mRewardType) {
        case kRewardCard:
            pWidget->setVisible(0);
            break;
        case kRewardPoster:
        case kRewardArt:
        case kRewardToy:
            // (all three start with it)
            ((cUIText*)pWidget)->setAsciiString(((const tPosterInfo*)mpReward)->mNameStringID);
            break;
        case kRewardVideo:
            break;
        }
    } else if (name == GetHashValue32("Square shape")) {
        mpGroup[kSquare] = pWidget;
        pWidget->setVisible(0);
    } else if (name == GetHashValue32("Horizontal shape")) {
        mpGroup[kHorizontal] = pWidget;
        pWidget->setVisible(0);
    } else if (name == GetHashValue32("Vertical shape")) {
        mpGroup[kVertical] = pWidget;
        pWidget->setVisible(0);
    } else if (name == GetHashValue32("Square bitmap")) {
        mpIcon[kSquare] = (cUIIcon*)pWidget;
    } else if (name == GetHashValue32("Horizontal bitmap")) {
        mpIcon[kHorizontal] = (cUIIcon*)pWidget;
    } else if (name == GetHashValue32("Vertical bitmap")) {
        mpIcon[kVertical] = (cUIIcon*)pWidget;
    }
    // The picture may have loaded before its widgets were made.
    if (mOrientation >= 0) {
        if (mpIcon[mOrientation] != 0 && mpGroup[mOrientation] != 0) {
            mpIcon[mOrientation]->setTexture(mTextureID);
            mpGroup[mOrientation]->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__21cFEStatePreviewRewardP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStatePreviewReward::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__21cFEStatePreviewReward);
#ifdef SKIP_ASM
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
bool cFEStatePreviewReward::onInputBegin(cUIInput* pInput)
{
    if (pInput->isPrevious()) {
        cUISoundInterface* sound = mpEngine->mpSound;
        if (sound == 0) {
            sound = &gUISoundNull;
        }
        if (sound != 0) {
            sound->playSound(cUISoundInterface::kMenuCancel);
        }
        for (int i = 0; i < kNumOrientations; i++) {
            if (mpIcon[i] != 0) {
                mpIcon[i]->setVisible(0);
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
// pReward: the record of that type, as cFEStateRewardGalleryBase::getReward returns it.
void cFEStatePreviewReward::setReward(int rewardType, void* pReward)
{
    mRewardType = rewardType;
    mpReward = pReward;
    switch (rewardType) {
    case kRewardPoster:
        loadTexture(((tPosterInfo*)pReward)->mpTextureFileName);
        break;
    case kRewardCard:
        loadTexture(((tTradingCardInfo*)pReward)->mpTextureFileName);
        break;
    case kRewardArt:
        loadTexture(((tConceptArtInfo*)pReward)->mpTextureFileName);
        break;
    case kRewardToy:
        loadTexture(((tToyInfo*)pReward)->mpTextureFileName);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadTexture__21cFEStatePreviewRewardPCc);
#ifdef SKIP_ASM
void cFEStatePreviewReward::loadTexture(const char* fileName)
{
    mTextureFileIndex =
        SSXApp->RealFE->getBoltFileManager()->requestFile(mCharID, fileName, kBoltFileType_Picture, 1, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateTextureLoad__21cFEStatePreviewReward);
#ifdef SKIP_ASM
// Shows the loaded picture in the frame of its shape.
void cFEStatePreviewReward::updateTextureLoad()
{
    cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
    if (!files->isFileLoaded(mCharID, mTextureFileIndex))
        return;
    SHAPEFILE* file = (SHAPEFILE*)files->getFileDataValue(mCharID, mTextureFileIndex);
    SHAPE* shape = INLINESHAPE_pointer(file, 0);
    short width = shape->width;
    short height = shape->height;
    if (height < width)
        mOrientation = kHorizontal;
    else if (width < height)
        mOrientation = kVertical;
    else
        mOrientation = kSquare;
    char name[12];
    SHAPE_name(file, 0, name);
    name[4] = 0;
    mTextureID = GrMan->AddTexture(shape, name, 0, 1, -1);
    files->releaseFile(mCharID, mTextureFileIndex);
    mTextureFileIndex = -1;
    if (mpIcon[mOrientation] != 0 && mpGroup[mOrientation] != 0) {
        mpIcon[mOrientation]->setTexture(mTextureID);
        mpGroup[mOrientation]->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __19cFEStateVideoPlayerP9cUIEngineP8cUIStateSc);
#ifdef SKIP_ASM
cFEStateVideoPlayer::cFEStateVideoPlayer(cUIEngine* pEngine, cUIState* pParentState, signed char userNum)
    : cFEState(pEngine, pParentState)
{
    char* videoFileName = mVideoFileName;
    char* audioFileName = mAudioFileName;
    mUserNum = userNum;
    videoFileName[0] = 0;
    audioFileName[0] = 0;
    mUpdatedOnce = 0;
    mRenderOnce = 0;
    mStopPending = 0;
    mpMoviePlayer = 0;
    mHashName = kFESTATE_VIDEOPLAYER;
    mInterruptible = 1;
    mOptions.SetDefaults();
    mOptions.sVideoFileName = videoFileName;
    mOptions.sAudioFileName = audioFileName;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", _$_19cFEStateVideoPlayer);
#ifdef SKIP_ASM
cFEStateVideoPlayer::~cFEStateVideoPlayer()
{
    delete mpMoviePlayer;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
void cFEStateVideoPlayer::onCreateScreen()
{
    mpMoviePlayer = new ("MoviePlayer", 0, 0) cMoviePlayer;
    Start();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onDestroyScreen__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
void cFEStateVideoPlayer::onDestroyScreen()
{
    delete mpMoviePlayer;
    mpMoviePlayer = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onRender2D__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
void cFEStateVideoPlayer::onRender2D()
{
    if (mpMoviePlayer != 0) {
        mRenderOnce = 1;
        mpMoviePlayer->asyncRender(0);
    }
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
// Leaves when the movie is over, or when the player wants to and a frame has been drawn.
void cFEStateVideoPlayer::onUpdate()
{
    if (mpMoviePlayer != 0) {
        mUpdatedOnce = 1;
        mpMoviePlayer->asyncUpdate();
        if ((mStopPending != 0 && mRenderOnce != 0) || mpMoviePlayer->mbMovieFinished != 0) {
            Stop();
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onInputBegin__19cFEStateVideoPlayerP8cUIInput);
#ifdef SKIP_ASM
bool cFEStateVideoPlayer::onInputBegin(cUIInput* pInput)
{
    if (mInterruptible != 0) {
        if (pInput->isNext() || pInput->isPrevious()) {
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
// audioFile: 0 when the sound is in the video.
void cFEStateVideoPlayer::setVideoSourceFiles(const char* videoFile, const char* audioFile)
{
    strcpy(mVideoFileName, videoFile);
    if (audioFile != 0) {
        strcpy(mAudioFileName, audioFile);
    } else {
        mAudioFileName[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", Start__19cFEStateVideoPlayer);
#ifdef SKIP_ASM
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
// (From peak3project's fork.)
cFEStateMountainRoom::cFEStateMountainRoom(cUIEngine* pEngine, signed char userNum) : cFEState(pEngine)
{
    mHashName = kFESTATE_MOUNTAINROOM;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    mpPassGroup = 0;
    mpPassIcon = 0;
    mpHelpText = 0;
    for (int i = 0; i < 5; i++) {
        mpRaceMarkers[i] = 0;
    }
    for (int i = 0; i < 3; i++) {
        mpSlopeStyleMarkers[i] = 0;
    }
    for (int i = 0; i < 3; i++) {
        mpRaceBackCountryMarkers[i] = 0;
    }
    for (int i = 0; i < 3; i++) {
        mpFreestyleBackCountryMarkers[i] = 0;
    }
    for (int i = 0; i < 3; i++) {
        mpSuperPipeMarkers[i] = 0;
    }
    for (int i = 0; i < 3; i++) {
        mpBigAirMarkers[i] = 0;
    }
    mpDoneElem = 0;
    mpNotDoneElem = 0;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    mCharID = player->getPlayerCharID(mUserNum);
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        if (!player->isPeakLocked(mUserNum, mCharID, peak)) {
            mPeakNum = peak;
        }
    }
    cBEStatInterface* stats = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    mLevel = stats->getStatLevel(cBELibrary_getRiderIndex(mUserNum));
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    tPeakPassInfo* peakPass = rewards->getPeakPass(mPeakNum, mCharID);
    mTextureFileIndex = -1;
    mFrontTextureID = -1;
    mpPeakPassInfo = peakPass;
    mpNotDoneElem = pEngine->getElement(GetHashValue32("dot_loc arrow"));
    mpDoneElem = pEngine->getElement(GetHashValue32("dot_visit arrow"));
    loadPeakPass();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", _$_20cFEStateMountainRoom);
#ifdef SKIP_ASM
cFEStateMountainRoom::~cFEStateMountainRoom()
{
    if (mTextureFileIndex >= 0) {
        SSXApp->RealFE->getBoltFileManager()->releaseFile(mCharID, mTextureFileIndex);
        mTextureFileIndex = -1;
    }
    if (mFrontTextureID >= 0) {
        GrMan->RemoveTexture(mFrontTextureID);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__20cFEStateMountainRoom);
#ifdef SKIP_ASM
void cFEStateMountainRoom::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("125mountainroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIText* number = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Numb 1"));
    if (number != 0) {
        number->setAsciiString("1");
    }
    number = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Numb 2"));
    if (number != 0) {
        number->setAsciiString("2");
    }
    number = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Numb 3"));
    if (number != 0) {
        number->setAsciiString("3");
    }
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(7);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__20cFEStateMountainRoomP8cUIState);
#ifdef SKIP_ASM
void cFEStateMountainRoom::onGainFocus(cUIState* pPrevState)
{
    updateMarkers();
    cFEState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__20cFEStateMountainRoomP8cUIThing);
#ifdef SKIP_ASM
// Keeps a widget and hides it.
template <class T> static inline void bindHidden(T*& member, cUIThing* pWidget)
{
    member = (T*)pWidget;
    pWidget->setVisible(0);
}

// Keeps the screen's widgets as they are made. The menu's rows get their number: 0 the peak pass, 1 to 3 the peaks.
void cFEStateMountainRoom::onWidgetCreate(cUIThing* pWidget)
{
    int name = pWidget->getHashName();
    if (name == GetHashValue32("screentitle")) {
        ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_TITLETrophyRoom"));
        return;
    }
    if (name == GetHashValue32("Group peak pass")) {
        bindHidden(mpPassGroup, pWidget);
        return;
    }
    if (name == GetHashValue32("Front")) {
        bindHidden(mpPassFrontGroup, pWidget);
        return;
    }
    if (name == GetHashValue32("peak pass")) {
        mpPassIcon = (cUIIcon*)pWidget;
        return;
    }
    if (name == GetHashValue32("level numb back") || name == GetHashValue32("level numb front")) {
        char levelPicture[20] = "nm1w";
        cUIEngine* engine = mpEngine;
        levelPicture[2] = (unsigned char)mLevel + '0';
        const cTextureElement* element = engine->getElement(GetHashValue32(levelPicture));
        ((cUIIcon*)pWidget)->setElement(element);
        return;
    }
    if (name == GetHashValue32("mrk_race_0")) {
        bindHidden(mpRaceMarkers[0], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_race_1")) {
        bindHidden(mpRaceMarkers[1], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_race_2")) {
        bindHidden(mpRaceMarkers[2], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_race_3")) {
        bindHidden(mpRaceMarkers[3], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_race_4")) {
        bindHidden(mpRaceMarkers[4], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_slopestyle_0")) {
        bindHidden(mpSlopeStyleMarkers[0], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_slopestyle_1")) {
        bindHidden(mpSlopeStyleMarkers[1], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_slopestyle_2")) {
        bindHidden(mpSlopeStyleMarkers[2], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_superpipe_0")) {
        bindHidden(mpSuperPipeMarkers[0], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_superpipe_1")) {
        bindHidden(mpSuperPipeMarkers[1], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_superpipe_2")) {
        bindHidden(mpSuperPipeMarkers[2], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_racebackcountry_0")) {
        bindHidden(mpRaceBackCountryMarkers[0], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_racebackcountry_1")) {
        bindHidden(mpRaceBackCountryMarkers[1], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_racebackcountry_2")) {
        bindHidden(mpRaceBackCountryMarkers[2], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_freestylebackcountry_0")) {
        bindHidden(mpFreestyleBackCountryMarkers[0], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_freestylebackcountry_1")) {
        bindHidden(mpFreestyleBackCountryMarkers[1], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_freestylebackcountry_2")) {
        bindHidden(mpFreestyleBackCountryMarkers[2], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_bigair_0")) {
        bindHidden(mpBigAirMarkers[0], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_bigair_1")) {
        bindHidden(mpBigAirMarkers[1], pWidget);
        return;
    }
    if (name == GetHashValue32("mrk_bigair_2")) {
        bindHidden(mpBigAirMarkers[2], pWidget);
        return;
    }
    if (name == GetHashValue32("Peak pass text")) {
        pWidget->setMiscData(0);
        return;
    }
    if (name == GetHashValue32("peak1")) {
        pWidget->setMiscData(1);
        return;
    }
    if (name == GetHashValue32("peak2")) {
        pWidget->setMiscData(2);
        return;
    }
    if (name == GetHashValue32("peak3")) {
        pWidget->setMiscData(3);
        return;
    }
    if (name == GetHashValue32("helptext")) {
        bindHidden(mpHelpText, pWidget);
        return;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onInputBegin__20cFEStateMountainRoomP8cUIInput);
#ifdef SKIP_ASM
// While the peak pass shows, the screen takes all input and back closes the pass.
bool cFEStateMountainRoom::onInputBegin(cUIInput* pInput)
{
    if (isPassVisible()) {
        if (pInput->isPrevious()) {
            cUISoundInterface* sound = mpEngine->mpSound;
            if (sound == 0) {
                sound = &gUISoundNull;
            }
            sound->playSound(cUISoundInterface::kMenuCancel);
            mpPassGroup->setVisible(0);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__20cFEStateMountainRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateMountainRoom::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key <= cUIMenu::kONMISC) {
        if (key < cUIMenu::kONOPTION) {
            reply = cUIMenu::kREPLY_DEFAULT;    // (a plain test for the two keys compiles differently)
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__20cFEStateMountainRoomP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateMountainRoom::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case kONNEXT: {
        int row = pWidget->getMiscData();
        if (row == 0) {
            showPassFront();
            break;
        }
        cUIState* nextState = mpEngine->mpCustom->getNextState(this, row - 1);
        mpEngine->mStateStack.push(nextState);
        break;
    }
    case kONPREV: {
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, pWidget->getMiscData());
        if (prevState == 0) {
            break;
        }
        mpEngine->mStateStack.push(prevState);
        break;
    }
    case kONGAINFOCUS: {
        if (mpHelpText == 0) {
            break;
        }
        int stringID = 0;
        switch (pWidget->getMiscData()) {
        case 0:
            stringID = GetHashValue32("kT_HELPViewPass");
            break;
        case 1:
            stringID = GetHashValue32("kT_HELPViewTrophies");
            break;
        case 2:
            if (mPeakNum > kPEAK_1) {
                stringID = GetHashValue32("kT_HELPViewTrophies");
            } else {
                stringID = GetHashValue32("kT_MAPHELPLockedPeak2");
            }
            break;
        case 3:
            if (mPeakNum >= kPEAK_3) {
                stringID = GetHashValue32("kT_HELPViewTrophies");
            } else {
                stringID = GetHashValue32("kT_MAPHELPLockedPeak3");
            }
            break;
        }
        mpHelpText->setVisible(1);
        mpHelpText->setUnicodeStringByID(stringID);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__20cFEStateMountainRoom);
#ifdef SKIP_ASM
void cFEStateMountainRoom::onUpdate()
{
    if (~mTextureFileIndex != 0) {      // (a plain != -1 compiles differently)
        updateTextureLoad();
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadPeakPass__20cFEStateMountainRoom);
#ifdef SKIP_ASM
void cFEStateMountainRoom::loadPeakPass()
{
    if (mTextureFileIndex < 0) {
        if (mpPeakPassInfo != 0) {
            mTextureFileIndex = SSXApp->RealFE->getBoltFileManager()->requestFile(
                mCharID, mpPeakPassInfo->mpTextureFileName, kBoltFileType_RewardTexture, 1, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateTextureLoad__20cFEStateMountainRoom);
#ifdef SKIP_ASM
void cFEStateMountainRoom::updateTextureLoad()
{
    cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
    if (mpPassIcon == 0) {
        return;
    }
    if (!files->isFileLoaded(mCharID, mTextureFileIndex)) {
        return;
    }
    SHAPEFILE* file = (SHAPEFILE*)files->getFileDataValue(mCharID, mTextureFileIndex);
    mFrontTextureID = GrMan->AddTexture(INLINESHAPE_pointer(file, 0), "pass", 0, 1, -1);
    mpPassIcon->setTexture(mFrontTextureID);
    // The player opened the pass before its picture was there.
    if (isPassVisible() && !isPassFrontVisible()) {
        showPassFront();
    }
    files->releaseFile(mCharID, mTextureFileIndex);
    mTextureFileIndex = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", showPassFront__20cFEStateMountainRoom);
#ifdef SKIP_ASM
void cFEStateMountainRoom::showPassFront()
{
    mpPassGroup->setVisible(1);
    if (mFrontTextureID >= 0) {
        mpPassFrontGroup->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateMarkers__20cFEStateMountainRoom);
#ifdef SKIP_ASM
// Shows the next marker of a list, as done when the character has a medal there.
#define SHOW_MARKER(markers, count)                    \
    {                                                  \
        if (medal <= kMEDAL_BRONZE)                    \
            markers[count]->setElement(mpDoneElem);    \
        else                                           \
            markers[count]->setElement(mpNotDoneElem); \
        markers[count++]->setVisible(1);               \
    }

// Marks each event of the race and freestyle trophies on the mountain, by whether the character has a medal there.
void cFEStateMountainRoom::updateMarkers()
{
    int raceCount = 0;
    int ssCount = 0;
    int hpCount = 0;
    int baCount = 0;
    int raceBACount = 0;
    int freeBACount = 0;
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        for (int trophy = 0; trophy < kTROPHY_NUM; trophy++) {
            if (trophy == kTROPHY_EXPLORE || trophy == kTROPHY_EARNINGS)
                continue;
            for (int i = 0; i < 5; i++) {
                int event = gMedalsInfo[peak][trophy][i].event;
                if (event < 0)
                    break;
                int characterID = mCharID;
                unsigned int medal = getChallengeMedal(mUserNum, characterID, peak, trophy, i);
                if (event == kGAMEEVENT_RACE) {
                    SHOW_MARKER(mpRaceMarkers, raceCount);
                } else if (event == kGAMEEVENT_SLOPESTYLE) {
                    SHOW_MARKER(mpSlopeStyleMarkers, ssCount);
                } else if (event == kGAMEEVENT_SUPERPIPE) {
                    SHOW_MARKER(mpSuperPipeMarkers, hpCount);
                } else if (event == kGAMEEVENT_BIGAIR) {
                    SHOW_MARKER(mpBigAirMarkers, baCount);
                } else if (event == kGAMEEVENT_RIVALTIME) {
                    SHOW_MARKER(mpRaceBackCountryMarkers, raceBACount);
                } else if (event == kGAMEEVENT_RIVALPOINTS) {
                    SHOW_MARKER(mpFreestyleBackCountryMarkers, freeBACount);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __16cFEStatePeakRoomP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStatePeakRoom::cFEStatePeakRoom(cUIEngine* pEngine, signed char userNum, int peakNum) : cFEState(pEngine)
{
    mHashName = kFESTATE_PEAKROOM;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getPlayerCharID(mUserNum);
    mPeakNum = peakNum;
    for (int i = kTROPHY_NUM - 1; i >= 0; i--) {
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
void cFEStatePeakRoom::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("126peakroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__16cFEStatePeakRoomP8cUIThing);
#ifdef SKIP_ASM
extern char* str_HuF[];         // the names of the five lines' medal backgrounds

// Keeps the screen's widgets as they are made: the four trophies (shown when won) and the five lines of the medal list.
void cFEStatePeakRoom::onWidgetCreate(cUIThing* pWidget)
{
    int name = pWidget->getHashName();
    if (name == GetHashValue32("screentitle")) {
        if (mPeakNum == kPEAK_3)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_Peak3name"));
        else if (mPeakNum == kPEAK_2)
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_Peak2name"));
        else
            ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_Peak1name"));
    }
    if (name == GetHashValue32("check")) {
        mpCheckElem = ((cUIIcon*)pWidget)->getElement();
        return;
    }
    if (name == GetHashValue32("nocheck")) {
        mpNoCheckElem = ((cUIIcon*)pWidget)->getElement();
        return;
    }
    if (name == GetHashValue32("helptext")) {
        bindHidden(mpHelpText, pWidget);
        return;
    }
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    for (int i = 0; i < kTROPHY_NUM; i++) {
        if (name == GetHashValue32(trophyWidgetNameTable[i])) {
            mpTrophyIcons[i] = (cUIIcon*)pWidget;
            if (rewards->isTrophyOwned(mUserNum, mCharID, mPeakNum, i)) {
                tTrophyInfo* trophy = rewards->getTrophy(mPeakNum, i);
                mpTrophyIcons[i]->setElement(getEngine()->getElement(GetHashValue32(trophy->mpIconName)));
            } else {
                mpTrophyIcons[i]->setVisible(0);
            }
            return;
        }
        if (name == GetHashValue32(categoryWidgetNameTable[i])) {
            pWidget->setMiscData(i);
            return;
        }
    }
    for (int j = 0; j < 5; j++) {
        if (name == GetHashValue32(str_HuF[j])) {
            mpMedalsBackground[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (name == GetHashValue32(modelWidgetNameTable[j])) {
            mpMedals[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (name == GetHashValue32(textModelWidgetNameTable[j])) {
            mpMedalsText[j] = (cUIText*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (name == GetHashValue32(textBlockWidgetNameTable[j])) {
            mpMedalsTextBackground[j] = pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (name == GetHashValue32(checkWidgetNameTable[j])) {
            mpMedalsCheckMark[j] = (cUIIcon*)pWidget;
            pWidget->setVisible(0);
            pWidget->setMiscData(j);
            return;
        }
        if (name == GetHashValue32(noCheckWidgetNameTable[j])) {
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
// Not cFEState's, which would put the menu back on the row it was left on.
void cFEStatePeakRoom::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__16cFEStatePeakRoomP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStatePeakRoom::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case kONNEXT:
        if (((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->isTrophyOwned(
                mUserNum, mCharID, mPeakNum, pWidget->getMiscData())) {
            cUIState* nextState =
                mpEngine->mpCustom->getNextState(this, (mPeakNum << 16) | pWidget->getMiscData());
            mpEngine->mStateStack.push(nextState);
        }
        break;
    case kONPREV: {
        int peakAndTrophy = (mPeakNum << 16) | pWidget->getMiscData();
        for (int i = 0; i < kTROPHY_NUM; i++) {
            if (mpTrophyIcons[i] != 0) {
                mpTrophyIcons[i]->setVisible(0);
            }
        }
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, peakAndTrophy);
        if (prevState != 0) {
            mpEngine->mStateStack.push(prevState);
        }
        break;
    }
    case kONGAINFOCUS:
        updateHelpText(pWidget->getMiscData());
        updateMedalsList(pWidget->getMiscData());
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__16cFEStatePeakRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStatePeakRoom::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    switch (Event) {
    default:
        break;
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kONNEXT: {
        cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        cUIThing* row = (cUIThing*)pMenu->mList.getByIndex(index);
        if (!rewards->isTrophyOwned(mUserNum, mCharID, mPeakNum, row->getMiscData())) {
            return cUIMenu::kREPLY_ERRORSOUND;
        }
        break;
    }
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateHelpText__16cFEStatePeakRoomi);
#ifdef SKIP_ASM
void cFEStatePeakRoom::updateHelpText(int trophyType)
{
    if (mpHelpText != 0) {
        if (((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->isTrophyOwned(
                mUserNum, mCharID, mPeakNum, trophyType)) {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPSelectGoal"));
        } else {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELP_LockedGoal"));
        }
        mpHelpText->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateMedalsList__16cFEStatePeakRoomi);
#ifdef SKIP_ASM
// Lists what a trophy asks for: each challenge with its medal and a check mark, or a cross.
// (The local pointers are needed: with the members in the second loop two of them are spilled the other way round.)
void cFEStatePeakRoom::updateMedalsList(int trophyType)
{
    cFEStatePeakRoom* self = this;
    int numEvents;
    cBERewardInterface* rewards;
    int i;
    cUIIcon** medals = self->mpMedals;
    cUIIcon** backgrounds = self->mpMedalsBackground;
    cUIText** names = self->mpMedalsText;
    cUIThing** nameBars = self->mpMedalsTextBackground;
    cUIIcon** checkMarks = self->mpMedalsCheckMark;
    cUIIcon** crossMarks = self->mpMedalsCrossMark;
    numEvents = countPeakEvents(self->mPeakNum, trophyType);
    for (int j = 0; j < 5; j++) {
        self->mpMedals[j]->setVisible(0);
        self->mpMedalsBackground[j]->setVisible(0);
        self->mpMedalsText[j]->setVisible(0);
        self->mpMedalsTextBackground[j]->setVisible(0);
        self->mpMedalsCheckMark[j]->setVisible(0);
        self->mpMedalsCrossMark[j]->setVisible(0);
    }
    rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    for (i = 0; i < numEvents; i++) {
        int medal = getChallengeMedal(self->mUserNum, self->mCharID, self->mPeakNum, trophyType, i);
        setChallengeName(names[i], self->mPeakNum, trophyType, i);
        names[i]->setVisible(1);
        nameBars[i]->setVisible(1);
        backgrounds[i]->setVisible(1);
        if (medal != kMEDAL_NONE) {
            tMedalInfo* medalInfo = rewards->getMedal(trophyType, medal);
            const cTextureElement* element =
                    self->getEngine()->getElement(GetHashValue32(medalInfo->mpIconName));
            medals[i]->setElement(element);
            medals[i]->setVisible(1);
            checkMarks[i]->setVisible(1);
        } else {
            crossMarks[i]->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __18cFEStateTrophyRoomP9cUIEngineScii);
#ifdef SKIP_ASM
cFEStateTrophyRoom::cFEStateTrophyRoom(cUIEngine* pEngine, signed char userNum, int peakNum, int trophyType)
    : cFEState(pEngine)
{
    mHashName = kFESTATE_TROPHYROOM;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    mpBigIcon = 0;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    mCharID = player->getPlayerCharID(mUserNum);
    player->discard();
    mPeakNum = peakNum;
    mTrophyType = trophyType;
    mNumLoadingFiles = 0;
    for (int i = 0; i < 5; i++) {
        mTextureIDs[i] = -1;
        mTextureFileIndex[i] = -1;
    }
    mCurSelection = -1;
    loadTextures();
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
void cFEStateTrophyRoom::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("127trophyroom"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onGainFocus__18cFEStateTrophyRoomP8cUIState);
#ifdef SKIP_ASM
// Not cFEState's, which would put the menu back on the row it was left on.
void cFEStateTrophyRoom::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetCreate__18cFEStateTrophyRoomP8cUIThing);
#ifdef SKIP_ASM
// Row 0 is the trophy, the rows below it are its challenges.
void cFEStateTrophyRoom::onWidgetCreate(cUIThing* pWidget)
{
    int name = pWidget->getHashName();
    if (name == GetHashValue32("bitmap")) {
        mpBigIcon = (cUIIcon*)pWidget;
        updateBigArt(mCurSelection);
        return;
    }
    if (name == GetHashValue32("stats")) {
        mpStats = (cUIText*)pWidget;
        pWidget->setVisible(0);
        return;
    }
    if (name == GetHashValue32("screentitle")) {
        int stringID = 0;
        switch (mTrophyType) {
        case kTROPHY_EARNINGS:
            stringID = GetHashValue32("kT_TITLEEarningsTrophy");
            break;
        case kTROPHY_EXPLORE:
            stringID = GetHashValue32("kT_TITLEExploreTrophy");
            break;
        case kTROPHY_RACE:
            stringID = GetHashValue32("kT_TITLERaceTrophy");
            break;
        case kTROPHY_FREESTYLE:
            stringID = GetHashValue32("kT_TITLEFSTrophy");
            break;
        }
        ((cUIText*)pWidget)->setUnicodeStringByID(stringID);
        return;
    }
    for (int i = 0; i < 6; i++) {
        if (name == GetHashValue32(eventWidgetNameTable[i])) {
            int numEvents = countPeakEvents(mPeakNum, mTrophyType);
            pWidget->setMiscData(i);
            if (numEvents < i) {
                pWidget->setVisible(0);
                pWidget->setStatic(1);
            } else if (i == 0) {
                ((cUIText*)pWidget)->setAsciiString(
                    ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->getTrophy(mPeakNum, mTrophyType)
                        ->mNameStringID);
            } else {
                setChallengeName((cUIText*)pWidget, mPeakNum, mTrophyType, i - 1);
            }
        } else if (name == GetHashValue32(textBlockWidgetNameTable[i])) {
            if (countPeakEvents(mPeakNum, mTrophyType) < i) {
                pWidget->setVisible(0);
                pWidget->setStatic(1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__18cFEStateTrophyRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateTrophyRoom::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__18cFEStateTrophyRoomP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateTrophyRoom::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case kONPREV: {
        if (mpBigIcon != 0) {
            mpBigIcon->setVisible(0);
        }
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, mPeakNum);
        if (prevState != 0) {
            mpEngine->mStateStack.push(prevState);
        }
        break;
    }
    case kONGAINFOCUS:
        mCurSelection = pWidget->getMiscData();
        updateBigArt(pWidget->getMiscData());
        updateStats(pWidget->getMiscData());
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onUpdate__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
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
// The picture of the selected row: the trophy or the medal, when the character has it.
void cFEStateTrophyRoom::updateBigArt(int index)
{
    if (index < 0) {
        mpBigIcon->setVisible(0);
        return;
    }
    int textureID = -1;
    if (index == 0) {
        if (((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->isTrophyOwned(
                mUserNum, mCharID, mPeakNum, mTrophyType)) {
            textureID = mTextureIDs[0];
        }
    } else {
        int medal = getChallengeMedal(mUserNum, mCharID, mPeakNum, mTrophyType, index - 1);
        if (medal != kMEDAL_NONE) {
            textureID = mTextureIDs[medal + 1];
        }
    }
    if (textureID < 0) {
        mpBigIcon->setVisible(0);
    } else {
        mpBigIcon->setVisible(1);
        mpBigIcon->setTexture(textureID);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateStats__18cFEStateTrophyRoomi);
#ifdef SKIP_ASM
void cFEStateTrophyRoom::updateStats(int index)
{
    if (mpStats != 0) {
        if (index == 0) {
            mpStats->setVisible(0);
        } else {
            mpStats->setVisible(1);
            setChallengeStats(mpStats, mUserNum, mCharID, mPeakNum, mTrophyType, index - 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", loadTextures__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
// Asks for the pictures of the trophy and of its four medals.
void cFEStateTrophyRoom::loadTextures()
{
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
    mTextureFileIndex[0] = files->requestFile(
        mCharID, rewards->getTrophy(mPeakNum, mTrophyType)->mpTextureFileName, kBoltFileType_RewardTexture, 1, 0);
    mNumLoadingFiles = 1;
    for (int medal = 0; medal < 4; medal++) {
        const char* fileName = rewards->getMedal(mTrophyType, medal)->mpTextureFileName;
        if (fileName != 0) {
            mTextureFileIndex[medal + 1] =
                files->requestFile(mCharID, fileName, kBoltFileType_RewardTexture, 1, 0);
            mNumLoadingFiles++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", updateTexturesLoad__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
void cFEStateTrophyRoom::updateTexturesLoad()
{
    cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
    for (int i = 0; i < 5; i++) {
        if (mTextureFileIndex[i] >= 0 && files->isFileLoaded(mCharID, mTextureFileIndex[i])) {
            SHAPEFILE* file = (SHAPEFILE*)files->getFileDataValue(mCharID, mTextureFileIndex[i]);
            mTextureIDs[i] = GrMan->AddTexture(INLINESHAPE_pointer(file, 0), "trph", 0, 1, -1);
            files->releaseFile(mCharID, mTextureFileIndex[i]);
            mTextureFileIndex[i] = -1;
            mNumLoadingFiles--;
            updateBigArt(mCurSelection);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", purgeTextures__18cFEStateTrophyRoom);
#ifdef SKIP_ASM
void cFEStateTrophyRoom::purgeTextures()
{
    cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
    for (int i = 0; i < 5; i++) {
        if (mTextureIDs[i] >= 0) {
            GrMan->RemoveTexture(mTextureIDs[i]);
        }
        mTextureIDs[i] = -1;
        if (mTextureFileIndex[i] >= 0) {
            files->releaseFile(mCharID, mTextureFileIndex[i]);
        }
        mTextureFileIndex[i] = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", __19cFEStateRewardsRoomP9cUIEngineSci);
#ifdef SKIP_ASM
cFEStateRewardsRoom::cFEStateRewardsRoom(cUIEngine* pEngine, signed char userNum, int inStore) : cFEState(pEngine)
{
    mHashName = kFESTATE_REWARDSROOM;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    mInStore = inStore;
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getPlayerCharID(mUserNum);
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onCreateScreen__19cFEStateRewardsRoom);
#ifdef SKIP_ASM
void cFEStateRewardsRoom::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("128rewardsroom"), 0);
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
// The menu's rows get their kind of reward, the texts beside them how many the character has.
void cFEStateRewardsRoom::onWidgetCreate(cUIThing* pWidget)
{
    int name = pWidget->getHashName();
    if (name == GetHashValue32("art")) {
        pWidget->setMiscData(kRewardArt);
    } else if (name == GetHashValue32("video")) {
        pWidget->setMiscData(kRewardVideo);
    } else if (name == GetHashValue32("poster")) {
        pWidget->setMiscData(kRewardPoster);
    } else if (name == GetHashValue32("toys")) {
        pWidget->setMiscData(kRewardToy);
    } else if (name == GetHashValue32("trading cards")) {
        pWidget->setMiscData(kRewardCard);
    } else if (name == GetHashValue32("cheat character")) {
        pWidget->setMiscData(kRewardCheatChar);
    } else if (name == GetHashValue32("txtmdl_0")) {
        setRewardsWidgetText(kRewardArt, (cUIText*)pWidget);
    } else if (name == GetHashValue32("txtmdl_1")) {
        setRewardsWidgetText(kRewardPoster, (cUIText*)pWidget);
    } else if (name == GetHashValue32("txtmdl_2")) {
        setRewardsWidgetText(kRewardToy, (cUIText*)pWidget);
    } else if (name == GetHashValue32("txtmdl_3")) {
        setRewardsWidgetText(kRewardCard, (cUIText*)pWidget);
    } else if (name == GetHashValue32("txtmdl_4")) {
        setRewardsWidgetText(kRewardCheatChar, (cUIText*)pWidget);
    } else if (name == GetHashValue32("txtmdl_5")) {
        setRewardsWidgetText(kRewardVideo, (cUIText*)pWidget);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetEvent__19cFEStateRewardsRoomP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateRewardsRoom::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case 0:
        break;
    case kONNEXT: {
        cUIState* nextState = mpEngine->mpCustom->getNextState(this, pWidget->getMiscData());
        mpEngine->mStateStack.push(nextState);
        break;
    }
    case kONPREV: {
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, pWidget->getMiscData());
        if (prevState != 0) {
            mpEngine->mStateStack.push(prevState);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", onWidgetMenu__19cFEStateRewardsRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateRewardsRoom::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key <= cUIMenu::kONMISC) {
        if (key < cUIMenu::kONOPTION) {
            reply = cUIMenu::kREPLY_DEFAULT;    // (a plain test for the two keys compiles differently)
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/festaterewards", setRewardsWidgetText__19cFEStateRewardsRoomiP7cUIText);
#ifdef SKIP_ASM
void cFEStateRewardsRoom::setRewardsWidgetText(int rewardType, cUIText* text)
{
    char count[256];
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    int total = rewards->getTotalNumRewards(rewardType);
    int owned = rewards->getNumOwnedRewards(mUserNum, mCharID, rewardType);
    sprintf(count, "%d / %d", owned, total);
    text->setAsciiString(count);
}
#endif
