#include "common.h"
#include "fe/uitemplatemap.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintecon.h"
#include "be/beintmission.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "fe/feasyncmanager.h"
#include "fe/festatecharequip.h"
#include "fe/ovstate.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "fe/ovstaterewardslist.h"
#include "fe/ovstates.h"
#include "fe/ovstatetransport.h"
#include "libc.h"
#include "main/ssxapp.h"
#include "pc_hook.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#include "ui/uithing.h"
#include "util/bxps2memcard.h"
#include "util/locale.h"
#include "util/string16.h"

// The menus' last row (names ours; a menu's row is its item's number from the top).
enum { kPeakRow_Mountain = 3 };

//100%
INCLUDE_ASM("fe/uitemplatemap", getPeakMapLocation);
#ifdef SKIP_ASM
/** The map's entry for an event of a peak; the first race of all for a kind that has no table (the earnings). */
extern "C" tMapLocation getPeakMapLocation(int peak, int location, int event)
{
    if (event == cUITemplate_MAP::kMAPEVENT_RACE)
        return kPeakRaceLocations[peak][location];
    else if (event == cUITemplate_MAP::kMAPEVENT_FREESTYLE)
        return kPeakFreestyleLocations[peak][location];
    else if (event == cUITemplate_MAP::kMAPEVENT_FREERIDE)
        return kPeakFreerideLocations[peak][location];
    return kPeakRaceLocations[0][0];
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", init__15cUITemplate_MAP);
#ifdef SKIP_ASM
/** A map opened during a race starts at the peak the riders are on. */
void cUITemplate_MAP::init()
{
    if (mMapStyle >= kMAPSTYLE_PAUSE_MAP)
        mPeak = ((cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace))->getLocation()->segmentID;
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onCreateScreen__15cUITemplate_MAPP9cUIScreenP8cUIState);
#ifdef SKIP_ASM
/** Starts at the peaks (the front end's map can start further on) and hides what its style has no use for. */
void cUITemplate_MAP::onCreateScreen(cUIScreen* screen, cUIState* pState)
{
    mpUIState = pState;
    mpScreen = screen;
    if (mMapStyle == kMAPSTYLE_BE_SELECTPEAKEVENT
        || mMapStyle == kMAPSTYLE_TRANSPORT
        || mMapStyle == kMAPSTYLE_EOE_TRANSPORT)
        cOVStateManager::addPDATemplate();
    if (mMapStyle != kMAPSTYLE_FE_SELECTPEAKEVENT
        || mMapFEStart == kMAPFESTARTPOINT_PEAK)
        mMapState = kMAPSTATE_SELECTPEAK;
    setShowInfo(0);
    mTransportPopupActive = 0;
    mPopupType = -1;
    mFEAsyncMapFileIndex = SSXApp->mFEAsyncManager->GetFreeAsyncFile();
    mMapPicType = kMAP_NONE;
    mpMap = (cUIIcon*)getWidget("MapPic");
    if (mpMap != 0)
        mpMap->setVisible(0);
    mScreenExiting = 0;
    setupPeakUnlock();
    setupEventUnlock();
    setupLayout();
    setupMapPic();
    setupPopup();
    if (mMapStyle >= kMAPSTYLE_PAUSE_MAP)
        setupPeakInfo();
    if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
        mpUIState->hideObjSafe("femaptab back");
        mpUIState->hideObjSafe("maptab");
        if (mMapStyle == kMAPSTYLE_FE_SELECTPEAKEVENT) {
            mpUIState->hideObjSafe("pdaart");
        } else {
            mpUIState->hideObjSafe("pdatitle");
            mpUIState->hideObjSafe("pdabuttons");
            mpUIState->hideObjSafe("locktab1");
            mpUIState->hideObjSafe("locktab2");
        }
    } else {
        mpUIState->hideObjSafe("feart");
        mpUIState->showObjSafe("title_title");
    }
    if (mMapStyle == kMAPSTYLE_EOE_TRANSPORT) {
        mpUIState->hideObjSafe("pdabtext2");
        mpUIState->hideObjSafe("pdaps2tri");
        mpUIState->hideObjSafe("pdaxbb");
        mpUIState->hideObjSafe("pdangcb");
    }
    mpUIState->hideObjSafe("PEAKno");
    mpUIState->hideObjSafe("pdaPEAKno back");
    mpUIState->hideObjSafe("fePEAKno back");
    mpUIState->hideObjSafe("SP_GameInfo");
    mpUIState->hideObjSafe("HelpText");
    mpUIState->hideObjSafe("peak1outline");
    mpUIState->hideObjSafe("peak2outline");
    mpUIState->hideObjSafe("peak3outline   ");
    mpUIState->hideObjSafe("P1you are here");
    mpUIState->hideObjSafe("P2you are here");
    mpUIState->hideObjSafe("P3you are here");
    mpUIState->hideObjSafe("SP_InfoDataTitle");
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onWidgetCreate__15cUITemplate_MAPP8cUIThing);
#ifdef SKIP_ASM
/** The list of the peaks starts at the first one, or at the riders'. It runs from the third peak down to the first. */
void cUITemplate_MAP::onWidgetCreate(cUIThing* pWidget)
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (pWidget->getHashName() == GetHashValue32("SP_PeakList")) {
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP)
            ((cUIMenu*)pWidget)->setSelectedByIndex(2);
        else
            ((cUIMenu*)pWidget)->setSelectedByIndex(2 - (unsigned char)pNewRaceInt->getLocation()->segmentID);
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onGainTransition__15cUITemplate_MAPb);
#ifdef SKIP_ASM
bool cUITemplate_MAP::onGainTransition(bool on)
{
    if (on) {
        setupMenuFocus(mMapState);
        setupMenus();
        setupLocationInfo();
        setShowInfo(mShowInfo);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onGainFocus__15cUITemplate_MAP);
#ifdef SKIP_ASM
void cUITemplate_MAP::onGainFocus()
{
    setupMenuFocus(mMapState);
    cAudioInterface::bxAudio()->EnterMapScreen();
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onDestroyScreen__15cUITemplate_MAP);
#ifdef SKIP_ASM
void cUITemplate_MAP::onDestroyScreen()
{
    SSXApp->mFEAsyncManager->UnloadFEAsyncFile(mFEAsyncMapFileIndex);
    if (mMapStyle == kMAPSTYLE_BE_SELECTPEAKEVENT
        || mMapStyle == kMAPSTYLE_TRANSPORT
        || mMapStyle == kMAPSTYLE_EOE_TRANSPORT) {
        cOVStateManager::removePDATemplate();
    }
    cAudioInterface::bxAudio()->LeaveMapScreen(0);
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", cUITemplate_MAP_isMapEventCompleted);
#ifdef SKIP_ASM
/**
 * Whether the rider has a medal of the event; a rival's challenge is done when the peak's own event of its kind is
 * open.
 */
bool cUITemplate_MAP::isMapEventCompleted(tMapLocation mapLocation, int peak)
{
    cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    int charID = cBELibrary_getCharacterID(0);
    if (mapLocation.location == kMAX_LOCATIONS)
        return false;
    if (mapLocation.gameEvent == kGAMEEVENT_RIVALTIME) {
        int event = kGAMEEVENT_TIME_PEAK1;
        if (peak == kPEAK_2)
            event = kGAMEEVENT_TIME_PEAK2;
        if (peak == kPEAK_3)
            event = kGAMEEVENT_TIME_PEAK3;
        return !pNewPlayerInt->isEventLocked(0, cBELibrary_getCharacterID(0), event);
    } else if (mapLocation.gameEvent == kGAMEEVENT_RIVALPOINTS) {
        int event = kGAMEEVENT_POINTS_PEAK1;
        if (peak == kPEAK_2)
            event = kGAMEEVENT_POINTS_PEAK2;
        if (peak == kPEAK_3)
            event = kGAMEEVENT_POINTS_PEAK3;
        return !pNewPlayerInt->isEventLocked(0, cBELibrary_getCharacterID(0), event);
    }
    return pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location) != kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", cUITemplate_MAP_isMapEventLocked);
#ifdef SKIP_ASM
/** Only the rivals' challenges and the peaks' own events are ever locked, and nothing is on the front end's map. */
bool32 cUITemplate_MAP::isMapEventLocked(int event, int peak)
{
    cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    if (mMapStyle < kMAPSTYLE_PAUSE_MAP)
        return 0;
    if (event == kGAMEEVENT_RIVALTIME)
        return pNewPlayerInt->isRivalEventLocked(0, cBELibrary_getCharacterID(0), peak, 1);
    if (event == kGAMEEVENT_RIVALPOINTS)
        return pNewPlayerInt->isRivalEventLocked(0, cBELibrary_getCharacterID(0), peak, 0);
    if (event >= kGAMEEVENT_TIME_PEAK1 && event <= kGAMEEVENT_POINTS_PEAK3)
        return pNewPlayerInt->isEventLocked(0, cBELibrary_getCharacterID(0), event);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupMenus__15cUITemplate_MAP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline bool hasEvent(int location) { return location != kMAX_LOCATIONS; }

/**
 * Gives every row of the menus its number, its colour and, for the events, its text: the location's name, the table's
 * or the challenge's. Rows without an event (kMAX_LOCATIONS) can't be chosen.
 */
void cUITemplate_MAP::setupMenus()
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cUIText* pText = getText("Peak3");
    if (pText != 0) {
        pText->setMiscData(kPEAK_3);
        setWidgetUnHiliteColor(pText, mbPeakUnlocked[kPEAK_3]);
    }
    pText = getText("Peak2");
    if (pText != 0) {
        pText->setMiscData(kPEAK_2);
        setWidgetUnHiliteColor(pText, mbPeakUnlocked[kPEAK_2]);
    }
    pText = getText("Peak1");
    if (pText != 0) {
        pText->setMiscData(kPEAK_1);
        setWidgetUnHiliteColor(pText, mbPeakUnlocked[kPEAK_1]);
    }
    pText = getText("Mountain");
    if (pText != 0) {
        pText->setMiscData(kPeakRow_Mountain);
        setWidgetUnHiliteColor(pText, 0);
    }
    char name[32];
    for (int i = 0; i < kPEAK_NUM; i++) {
        sprintf(name, "Peak%dRaceGoal", i + 1);
        pText = getText(name);
        pText->setMiscData(kMAPEVENT_RACE);
        setWidgetUnHiliteColor(pText, mbEventUnlocked[kMAPEVENT_RACE]);
        sprintf(name, "Peak%dFreestyleGoal", i + 1);
        pText = getText(name);
        pText->setMiscData(kMAPEVENT_FREESTYLE);
        setWidgetUnHiliteColor(pText, mbEventUnlocked[kMAPEVENT_FREESTYLE]);
        sprintf(name, "Peak%dFreerideGoal", i + 1);
        pText = getText(name);
        pText->setMiscData(kMAPEVENT_FREERIDE);
        setWidgetUnHiliteColor(pText, mbEventUnlocked[kMAPEVENT_FREERIDE]);
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
            pText->setStatic(1);
            pText->setVisible(0);
        }
        sprintf(name, "Peak%dEarningsGoal", i + 1);
        pText = getText(name);
        pText->setMiscData(kMAPEVENT_EARNINGS);
        setWidgetUnHiliteColor(pText, mbEventUnlocked[kMAPEVENT_EARNINGS]);
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
            pText->setStatic(1);
            pText->setVisible(0);
        }
    }
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        for (int event = 0; event < kMAPEVENT_EARNINGS; event++) {
            int count;
            char nameFormat[24];
            if (event == kMAPEVENT_RACE) {
                count = kNumRaces;
                strcpy(nameFormat, "Peak%dRaceLoc%d");
            } else if (event == kMAPEVENT_FREESTYLE) {
                count = kNumFreestyle;
                strcpy(nameFormat, "Peak%dFreestyleLoc%d");
            } else {
                count = kNumFreeride;
                strcpy(nameFormat, "Peak%dFreerideLoc%d");
            }
            for (int loc = 0; loc < count; loc++) {
                tMapLocation mapLocation = kPeakRaceLocations[peak][loc];
                if (event == kMAPEVENT_FREESTYLE)
                    mapLocation = kPeakFreestyleLocations[peak][loc];
                if (event == kMAPEVENT_FREERIDE)
                    mapLocation = kPeakFreerideLocations[peak][loc];
                if (event == kMAPEVENT_RACE || event == kMAPEVENT_FREESTYLE)
                    mbLocationEventCompleted[peak][event][loc] = isMapEventCompleted(mapLocation, peak);
                sprintf(name, nameFormat, peak + 1, loc);
                pText = getText(name);
                if (mMapStyle < kMAPSTYLE_PAUSE_MAP
                    && mapLocation.disableInSingleEvent != 0) {
                    mbLocationUnlocked[peak][event][loc] = 0;
                    if (pText != 0) {
                        pText->setVisible(0);
                        pText->setStatic(1);
                    }
                } else {
                    mbLocationUnlocked[peak][event][loc]
                        = !isMapEventLocked(mapLocation.gameEvent, peak);
                }
                if (hasEvent(mapLocation.location))
                    setWidgetUnHiliteColor(pText, mbLocationUnlocked[peak][event][loc]);
                if (hasEvent(mapLocation.location)) {
                    if (mapLocation.useLocationAsLabel == true) {
                        pText->setAsciiString(pNewRaceInt->getLocationName(mapLocation.location));
                    } else if (strcmp(mapLocation.labelName, "")) {
                        pText->setAsciiString(mapLocation.labelName);
                    } else if (mapLocation.gameEvent == kGAMEEVENT_RIVALTIME) {
                        unsigned short text[200];
                        unsigned short format[24];
                        strcpy3(format, "%S");
                        sprintf1(text, format, pNewRaceInt->getLocationName(mapLocation.location));
                        pText->setUnicodeString(text);
                    } else {
                        pText->setUnicodeString(getPeakChallengeEventName(mapLocation.gameEvent));
                    }
                    pText->setMiscData(loc);
                } else if (pText != 0) {
                    pText->setStatic(1);
                }
            }
        }
    }
    pText = getText("ConfirmMenu_Yes");
    if (pText != 0) {
        pText->setMiscData(0);
        pText->setColour(kMAPCOLOR_REGULAR);
    }
    pText = getText("ConfirmMenu_No");
    if (pText != 0) {
        pText->setMiscData(1);
        pText->setColour(kMAPCOLOR_REGULAR);
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupEventUnlock__15cUITemplate_MAP);
#ifdef SKIP_ASM
void cUITemplate_MAP::setupEventUnlock()
{
    mbEventUnlocked[kMAPEVENT_EARNINGS] = 0;
    mbEventUnlocked[kMAPEVENT_RACE] = 1;
    mbEventUnlocked[kMAPEVENT_FREESTYLE] = 1;
    if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
        mbEventUnlocked[kMAPEVENT_FREERIDE] = 0;
    } else {
        mbEventUnlocked[kMAPEVENT_FREERIDE] = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupPeakUnlock__15cUITemplate_MAP);
#ifdef SKIP_ASM
/** A peak is open when the rider's character has it; with two players, when either's has. */
void cUITemplate_MAP::setupPeakUnlock()
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    mbPeakUnlocked[0] = 1;
    mbPeakUnlocked[1] = 1;
    mbPeakUnlocked[2] = 1;
    for (int peak = 1; peak < kPEAK_NUM; peak++) {
        if (pNewRaceInt->getGamePath() == kGAMEPATH_MULTIPLAYER) {
            if (pNewPlayerInt->isPeakLocked(0, pNewPlayerInt->getPlayerCharID(0), peak)
                && pNewPlayerInt->isPeakLocked(1, pNewPlayerInt->getPlayerCharID(1), peak))
                mbPeakUnlocked[peak] = 0;
        } else {
            if (pNewPlayerInt->isPeakLocked1(0, peak))
                mbPeakUnlocked[peak] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupScreenExit__15cUITemplate_MAP);
#ifdef SKIP_ASM
void cUITemplate_MAP::setupScreenExit()
{
    mScreenExiting = 1;
    mMapTextureSet = 0;
    if (mpMap != 0)
        mpMap->setVisible(0);
}
#endif

INCLUDE_ASM("fe/uitemplatemap", cUITemplate_MAP_onWidgetEvent);

//100%
INCLUDE_ASM("fe/uitemplatemap", onWidgetMenu__15cUITemplate_MAPP7cUIMenuUi);
#ifdef SKIP_ASM
int cUITemplate_MAP::onWidgetMenu(cUIMenu* pMenu, unsigned int event)
{
    if (event == cUIMenu::kONNEXT || event == cUIMenu::kONMISC || event == cUIMenu::kONOPTION)
        return 0;
    return 0x101;
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onInputBegin__15cUITemplate_MAPP8cUIInput);
#ifdef SKIP_ASM
bool cUITemplate_MAP::onInputBegin(cUIInput* input)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onInputAlways__15cUITemplate_MAPP8cUIInput);
#ifdef SKIP_ASM
/** Up and down: the info follows the row. */
void cUITemplate_MAP::onInputAlways(cUIInput* pInput)
{
    if (!pInput->isUp()) {
        if (!pInput->isDown())
            return;
    }
    if (mMapState == kMAPSTATE_SELECTPEAK) {
        setupPeakInfo();
        setupLayout();
    }
    if (mMapState == kMAPSTATE_SELECTGOAL) {
        setupPeakGoals();
        setupLayout();
    }
    if (mMapState == kMAPSTATE_SELECTLOCATION)
        setupLocationInfo();
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", onUpdate__15cUITemplate_MAP);
#ifdef SKIP_ASM
/** Fades the picture in once its file is there, with what lies on it, and marks the peak the riders are on. */
void cUITemplate_MAP::onUpdate()
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (mMapTextureSet) {
        if (mMapPicAlpha < 1.0f)
            mMapPicAlpha += 0.1f;
        cUIIcon* pMap = mpMap;
        tARGB colour = pMap->mColour;
        colour.A = mMapPicAlpha;
        pMap->setColour(colour);
        mpMap->setVisible(1);
        if (mMapState == kMAPSTATE_SELECTPEAK) {
            mpUIState->showObjSafe("peak1outline");
            mpUIState->showObjSafe("peak2outline");
            mpUIState->showObjSafe("peak3outline   ");
        } else {
            mpUIState->showObjSafe("Indicators");
        }
    } else {
        mMapPicAlpha = 0.0f;
        mpMap->setVisible(0);
        if (mMapState == kMAPSTATE_SELECTPEAK) {
            mpUIState->hideObjSafe("peak1outline");
            mpUIState->hideObjSafe("peak2outline");
            mpUIState->hideObjSafe("peak3outline   ");
        } else {
            mpUIState->hideObjSafe("Indicators");
        }
    }
    if (mScreenExiting)
        return;
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        char name[32];
        sprintf(name, "P%dyou are here", peak + 1);
        if (mMapTextureSet && mMapState == kMAPSTATE_SELECTPEAK && peak == pNewRaceInt->getLocation()->segmentID
            && !mShowInfo && mMapStyle >= kMAPSTYLE_PAUSE_MAP)
            mpUIState->showObjSafe(name);
        else
            mpUIState->hideObjSafe(name);
    }
    cFEAsyncManager* pAsyncMan = SSXApp->mFEAsyncManager;
    if (pAsyncMan->GetFileStatus(mFEAsyncMapFileIndex) == kFileLoaded && !mMapTextureSet) {
        if (mpMap != 0) {
            mpMap->setTexture(pAsyncMan->fileList[mFEAsyncMapFileIndex].texID);
            mMapTextureSet = 1;
            mMapPicAlpha = 0.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupLayout__15cUITemplate_MAP);
#ifdef SKIP_ASM
/** Shows what belongs to the map's state. The last row, the mountain or the earnings, has no info of its own. */
void cUITemplate_MAP::setupLayout()
{
    char name[32];
    char listName[32];
    char peakName[32];
    cUIText* pTitle = getText("SubTitle");
    switch (mMapState) {
    case kMAPSTATE_SELECTPEAK: {
        pTitle->setUnicodeStringByID(GetHashValue32("kT_240SelectPeak"));
        mpUIState->showObjSafe("SelectPeak");
        mpUIState->hideObjSafe("SP_Info");
        mpUIState->hideObjSafe("SelectPeakGoal");
        mpUIState->hideObjSafe("SelectEvent");
        if (mTransportPopupActive == 0)
            mpUIState->showObjSafe("Locks");
        int row = 0;
        mpUIState->hideObjSafe("Indicators");
        mpUIState->hideObjSafe("SP_Info");
        cUIMenu* pList = getMenu("SP_PeakList");
        if (pList != 0)
            row = pList->mScrollItemCurrent;
        if (mShowInfo != 0 && row != kPeakRow_Mountain)
            mpUIState->showObjSafe("SP_Info");
        if (row == kPeakRow_Mountain) {
            mpUIState->hideObjSafe("maptab");
            mpUIState->hideObjSafe("pdamaptab back");
            mpUIState->hideObjSafe("pdabtext1");
            mpUIState->hideObjSafe("pdaps2x");
            mpUIState->hideObjSafe("pdaxba");
            mpUIState->hideObjSafe("pdangca");
        } else if (mMapStyle >= kMAPSTYLE_PAUSE_MAP) {
            mpUIState->showObjSafe("maptab");
            mpUIState->showObjSafe("pdamaptab back");
            mpUIState->showObjSafe("pdabtext1");
            mpUIState->showObjSafe("pdaps2x");
            mpUIState->showObjSafe("pdaxba");
            mpUIState->showObjSafe("pdangca");
        }
        PC_HOOK(track_packs_row, this);     // PC: the 4th row, "Track Packs" (pc/fe/trackpacks.cpp)
        break;
    }
    case kMAPSTATE_SELECTGOAL: {
        int row = 0;
        pTitle->setUnicodeStringByID(GetHashValue32("kT_FESelPeakGoal"));
        mpUIState->hideObjSafe("SelectPeak");
        mpUIState->showObjSafe("SelectPeakGoal");
        mpUIState->hideObjSafe("SelectEvent");
        mpUIState->hideObjSafe("Locks");
        mpUIState->showObjSafe("Indicators");
        mpUIState->hideObjSafe("peak0indicators");
        mpUIState->hideObjSafe("peak1indicators");
        mpUIState->hideObjSafe("peak2indicators");
        sprintf(name, "peak%dindicators", mPeak);
        mpUIState->showObjSafe(name);
        mpUIState->hideObjSafe("SPG_RaceFSEvents");
        mpUIState->hideObjSafe("SPG_FreerideGoals");
        mpUIState->hideObjSafe("SPG_EarningsGoals");
        mpUIState->hideObjSafe("SPG_InfoBack");
        sprintf(listName, "SPG_Peak%dGoals", mPeak + 1);
        cUIMenu* pList = getMenu(listName);
        if (pList != 0)
            row = pList->mScrollItemCurrent;
        if (mShowInfo != 0 || row == kMAPEVENT_EARNINGS) {
            mpUIState->showObjSafe("SPG_InfoBack");
            switch (row) {
            case kMAPEVENT_RACE:
            case kMAPEVENT_FREESTYLE:
                mpUIState->showObjSafe("SPG_RaceFSEvents");
                break;
            case kMAPEVENT_FREERIDE:
                mpUIState->showObjSafe("SPG_FreerideGoals");
                break;
            case kMAPEVENT_EARNINGS:
                mpUIState->showObjSafe("SPG_EarningsGoals");
                break;
            }
        }
        if (row == kMAPEVENT_EARNINGS) {
            mpUIState->hideObjSafe("maptab");
            mpUIState->hideObjSafe("pdamaptab back");
            mpUIState->hideObjSafe("pdabtext1");
            mpUIState->hideObjSafe("pdaps2x");
            mpUIState->hideObjSafe("pdaxba");
            mpUIState->hideObjSafe("pdangca");
        } else if (mMapStyle >= kMAPSTYLE_PAUSE_MAP) {
            mpUIState->showObjSafe("maptab");
            mpUIState->showObjSafe("pdamaptab back");
            mpUIState->showObjSafe("pdabtext1");
            mpUIState->showObjSafe("pdaps2x");
            mpUIState->showObjSafe("pdaxba");
            mpUIState->showObjSafe("pdangca");
        }
        break;
    }
    case kMAPSTATE_SELECTLOCATION:
        if (mSelectedEvent == kMAPEVENT_RACE) {
            mpUIState->hideObjSafe("Locks");
            pTitle->setUnicodeStringByID(GetHashValue32("kT_FESelRaceEvent"));
        } else if (mSelectedEvent == kMAPEVENT_FREESTYLE) {
            mpUIState->hideObjSafe("Locks");
            pTitle->setUnicodeStringByID(GetHashValue32("kT_FESelFSEvent"));
        } else {
            mpUIState->hideObjSafe("Locks");
            pTitle->setUnicodeStringByID(GetHashValue32("kT_FESelFREvent"));
        }
        mpUIState->hideObjSafe("SelectPeak");
        mpUIState->hideObjSafe("SelectPeakGoal");
        mpUIState->showObjSafe("SelectEvent");
        mpUIState->showObjSafe("Indicators");
        mpUIState->hideObjSafe("peak0indicators");
        mpUIState->hideObjSafe("peak1indicators");
        mpUIState->hideObjSafe("peak2indicators");
        sprintf(name, "peak%dindicators", mPeak);
        mpUIState->showObjSafe(name);
        mpUIState->hideObjSafe("SE_Info");
        if (mShowInfo != 0)
            mpUIState->showObjSafe("SE_Info");
        setupLocationInfo();
        mpUIState->hideObjSafe("peak0indicators");
        mpUIState->hideObjSafe("peak1indicators");
        mpUIState->hideObjSafe("peak2indicators");
        sprintf(peakName, "peak%dindicators", mPeak);
        mpUIState->showObjSafe(peakName);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupMenuFocus__15cUITemplate_MAPi);
#ifdef SKIP_ASM
static inline cUIThing* hideMenu(cUITemplate_MAP* pTemplate, const char* pName)
{
    cUIThing* pMenu = pTemplate->getWidget(pName);
    if (pMenu != 0) {
        pMenu->setFocus(0);
        pMenu->setVisible(0);
    }
    return pMenu;
}

/** Goes to a state: all menus go, then its own comes back with the focus; the transport's question goes before all. */
void cUITemplate_MAP::setupMenuFocus(int mapState)
{
    setShowInfo(0);
    mMapState = mapState;
    cUIThing* pPeakList = hideMenu(this, "SP_PeakList");
    cUIThing* pPeak1Goals = hideMenu(this, "SPG_Peak1Goals");
    cUIThing* pPeak2Goals = hideMenu(this, "SPG_Peak2Goals");
    cUIThing* pPeak3Goals = hideMenu(this, "SPG_Peak3Goals");
    cUIThing* pPeak1Race = hideMenu(this, "Peak1RaceLocations");
    cUIThing* pPeak1Freestyle = hideMenu(this, "Peak1FreestyleLocations");
    cUIThing* pPeak1Freeride = hideMenu(this, "Peak1FreerideLocations");
    cUIThing* pPeak2Race = hideMenu(this, "Peak2RaceLocations");
    cUIThing* pPeak2Freestyle = hideMenu(this, "Peak2FreestyleLocations");
    cUIThing* pPeak2Freeride = hideMenu(this, "Peak2FreerideLocations");
    cUIThing* pPeak3Race = hideMenu(this, "Peak3RaceLocations");
    cUIThing* pPeak3Freestyle = hideMenu(this, "Peak3FreestyleLocations");
    cUIThing* pPeak3Freeride = hideMenu(this, "Peak3FreerideLocations");
    cUIThing* pConfirm = hideMenu(this, "ConfirmMenu");
    if (mTransportPopupActive != 0) {
        mpUIState->hideObjSafe("Locks");
        pConfirm->setFocus(1);
        pConfirm->setVisible(1);
        if (mPopupType == kMAPPOPUP_TRANSPORT) {
            cUIThing* pNo = getWidget("ConfirmMenu_No");
            pNo->setVisible(1);
            pNo->setStatic(0);
        } else {
            cUIThing* pNo = getWidget("ConfirmMenu_No");
            pNo->setVisible(0);
            pNo->setStatic(1);
        }
        return;
    }
    switch (mMapState) {
    case kMAPSTATE_SELECTPEAK:
        setupPeakInfo();
        if (pPeakList != 0) {
            pPeakList->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
            pPeakList->setFocus(1);
            pPeakList->setVisible(1);
        }
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
            getText("title_title")->setUnicodeStringByID(GetHashValue32("kT_240SelectPeak"));
        }
        break;
    case kMAPSTATE_SELECTGOAL:
        setupPeakGoals();
        if (mPeak == kPEAK_1 && pPeak1Goals != 0) {
            pPeak1Goals->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
            pPeak1Goals->setVisible(1);
            pPeak1Goals->setFocus(1);
        } else if (mPeak == kPEAK_2 && pPeak2Goals != 0) {
            pPeak2Goals->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
            pPeak2Goals->setVisible(1);
            pPeak2Goals->setFocus(1);
        } else if (pPeak3Goals != 0) {
            pPeak3Goals->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
            pPeak3Goals->setVisible(1);
            pPeak3Goals->setFocus(1);
        }
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
            getText("title_title")->setUnicodeStringByID(GetHashValue32("kT_FEHelpSelectMode"));
        }
        break;
    case kMAPSTATE_SELECTLOCATION: {
        cUIThing* pMenu = 0;
        if (mPeak == kPEAK_1) {
            if (mSelectedEvent == kMAPEVENT_RACE)
                pMenu = pPeak1Race;
            else if (mSelectedEvent == kMAPEVENT_FREESTYLE)
                pMenu = pPeak1Freestyle;
            else if (mSelectedEvent == kMAPEVENT_FREERIDE)
                pMenu = pPeak1Freeride;
        } else if (mPeak == kPEAK_2) {
            if (mSelectedEvent == kMAPEVENT_RACE)
                pMenu = pPeak2Race;
            else if (mSelectedEvent == kMAPEVENT_FREESTYLE)
                pMenu = pPeak2Freestyle;
            else if (mSelectedEvent == kMAPEVENT_FREERIDE)
                pMenu = pPeak2Freeride;
        } else if (mPeak == kPEAK_3) {
            if (mSelectedEvent == kMAPEVENT_RACE)
                pMenu = pPeak3Race;
            else if (mSelectedEvent == kMAPEVENT_FREESTYLE)
                pMenu = pPeak3Freestyle;
            else if (mSelectedEvent == kMAPEVENT_FREERIDE)
                pMenu = pPeak3Freeride;
        }
        if (pMenu != 0) {
            pMenu->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
            pMenu->setVisible(1);
            pMenu->setFocus(1);
        }
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
            getText("title_title")->setUnicodeStringByID(GetHashValue32("kT_240SelectEvent"));
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupMapPic__15cUITemplate_MAP);
#ifdef SKIP_ASM
/** Loads the picture of the mountain, or of the chosen peak. */
void cUITemplate_MAP::setupMapPic()
{
    cFEAsyncManager* pAsyncMan = SSXApp->mFEAsyncManager;
    switch (mMapState) {
    case kMAPSTATE_SELECTPEAK:
        if (mMapPicType != kMAP_3PEAK) {
            pAsyncMan->UnloadFEAsyncFile(mFEAsyncMapFileIndex);
            pAsyncMan->Load3PeakPic(mFEAsyncMapFileIndex, true);
            mMapPicType = kMAP_3PEAK;
            mMapTextureSet = 0;
        }
        break;
    case kMAPSTATE_SELECTGOAL:
    case kMAPSTATE_SELECTLOCATION:
        if (mMapPicType != mPeak + kMAP_PEAKA) {
            pAsyncMan->UnloadFEAsyncFile(mFEAsyncMapFileIndex);
            pAsyncMan->Load1PeakPic(mPeak, mFEAsyncMapFileIndex, true);
            mMapPicType = mPeak + kMAP_PEAKA;
            mMapTextureSet = 0;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupPopup__15cUITemplate_MAP);
#ifdef SKIP_ASM
/** Asks whether to be taken there; without the money for it there is only "OK". */
void cUITemplate_MAP::setupPopup()
{
    if (mTransportPopupActive != 0) {
        mpUIState->showObjSafe("ConfirmPopup");
        cUIMenu* pMenu = getMenu("ConfirmMenu");
        if (pMenu != 0)
            pMenu->setSelectedByIndex(0);
        if (mTransportPopupActive != 0) {
            mpUIState->hideObjSafe("Popup1");
            mpUIState->showObjSafe("Popup2");
            mpUIState->hideObjSafe("maptab");
            cUIText* pText = getText("P2_TransportNow");
            if (mMapState == kMAPSTATE_SELECTPEAK) {
                if (pText != 0)
                    pText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNGoPeakNow"));
            } else {
                if (pText != 0)
                    pText->setUnicodeStringByID(GetHashValue32("kT_MAPTransArea"));
            }
        }
        mpUIState->hideObjSafe("ConfirmMenu_No_x");
        cUIText* pYes = getText("ConfirmMenu_Yes");
        cUIThing* pNo = getWidget("ConfirmMenu_No");
        if (mPopupType == kMAPPOPUP_TRANSPORT_NOMONEY) {
            if (pYes != 0)
                pYes->setUnicodeStringByID(GetHashValue32("kT_BTNOK"));
            if (pNo != 0) {
                pNo->setVisible(0);
                pNo->setStatic(1);
            }
            mpUIState->hideObjSafe("ConfirmMenu_No");
        } else {
            if (pYes != 0)
                pYes->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
            if (pNo != 0) {
                pNo->setVisible(1);
                pNo->setStatic(0);
            }
            mpUIState->showObjSafe("ConfirmMenu_No");
        }
    } else {
        mpUIState->hideObjSafe("ConfirmPopup");
        mpUIState->showObjSafe("maptab");
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", cUITemplate_MAP_setShowInfo);
#ifdef SKIP_ASM
/** Map or info; the button's text says what the other one is. */
void cUITemplate_MAP::setShowInfo(int show)
{
    mShowInfo = show;
    cUIText* pText = getText("maptab text");
    if (mShowInfo)
        pText->setUnicodeStringByID(GetHashValue32("kT_BTNShowMap"));
    else
        pText->setUnicodeStringByID(GetHashValue32("kT_BTNShowInfo"));
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupPeakInfo__15cUITemplate_MAP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (The event is taken by reference: retail keeps each one in memory.)
static inline bool isEvent(int gameEvent, const int& event) { return gameEvent == event; }

/**
 * The info beside the peaks: ticks on the peaks whose four trophies the rider has, locks on the closed ones, and for
 * the row under the cursor the help line and how much is done: a peak's four goals, or for the mountain the whole game
 * (gold medals, rivals, challenges, collectibles, highlights, each a fifth of the percentage).
 */
void cUITemplate_MAP::setupPeakInfo()
{
    cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    cBEMissionInterface* pMissionInt = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    cBEEconInterface* pEconInt = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBEScoreInterface* pScoreInt = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    int charID = cBELibrary_getCharacterID(0);
    if (mTransportPopupActive != 0) {
        mpUIState->hideObjSafe("SP_PeakList Art");
        mpUIState->hideObjSafe("phl");
        mpUIState->hideObjSafe("Locks");
    } else {
        mpUIState->showObjSafe("SP_PeakList Art");
        mpUIState->showObjSafe("phl");
        mpUIState->showObjSafe("Locks");
    }
    mpUIState->hideObjSafe("peaklistcheck0");
    mpUIState->hideObjSafe("peaklist emptybox0");
    mpUIState->hideObjSafe("lock0");
    char checkName[32];
    char boxName[32];
    for (int i = 0; i < kPEAK_NUM; i++) {
        sprintf(checkName, "peaklist check%d", i + 1);
        if (pRewardInt->isTrophyOwned(0, charID, i, kTROPHY_RACE)
            && pRewardInt->isTrophyOwned(0, charID, i, kTROPHY_FREESTYLE)
            && pRewardInt->isTrophyOwned(0, charID, i, kTROPHY_EXPLORE)
            && pRewardInt->isTrophyOwned(0, charID, i, kTROPHY_EARNINGS)) {
            mpUIState->showObjSafe(checkName);
        } else {
            mpUIState->hideObjSafe(checkName);
        }
    }
    if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
        cUIThing* pMountain = getWidget("Mountain");
        pMountain->setStatic(1);
        pMountain->setVisible(0);
    }
    PC_HOOK(track_packs_row, this);         // PC: the 4th row, "Track Packs", stays (pc/fe/trackpacks.cpp)
    mpUIState->hideObjSafe("PEAKno");
    mpUIState->hideObjSafe("pdaPEAKno back");
    mpUIState->hideObjSafe("fePEAKno back");
    for (int i = 0; i < kPEAK_NUM; i++) {
        sprintf(checkName, "lock%d", i + 1);
        sprintf(boxName, "peaklist emptybox%d", i + 1);
        if (mMapState == kMAPSTATE_SELECTPEAK && mbPeakUnlocked[i] == 0) {
            mpUIState->hideObjSafe(boxName);
        } else {
            mpUIState->hideObjSafe(checkName);
            if (mMapStyle < kMAPSTYLE_PAUSE_MAP)
                mpUIState->hideObjSafe(boxName);
        }
    }
    cUIText* pHelpText = getText("HelpText");
    pHelpText->setVisible(0);
    cUIMenu* pPeakList = getMenu("SP_PeakList");
    if (pPeakList == 0)
        return;
    cUIThing* pSelected = pPeakList->mpSelected;
    if (pSelected == 0)
        return;
    if (pSelected->mMiscData < kPeakRow_Mountain) {
        mpUIState->hideObjSafe("SP_GameInfo");
        int peak = pSelected->mMiscData;
        pHelpText->setVisible(1);
        if (mbPeakUnlocked[peak] != 0) {
            if (mMapStyle < kMAPSTYLE_PAUSE_MAP)
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_FEChoosePeakSelMode"));
            else
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_MAPHELPOnPeak"));
        } else if (peak == kPEAK_2) {
            if (mMapStyle < kMAPSTYLE_PAUSE_MAP)
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_10HELPUnlockPeak2"));
            else
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_MAPHELPLockedPeak2"));
        } else if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
            pHelpText->setUnicodeStringByID(GetHashValue32("kT_10HELPUnlockPeak3"));
        } else {
            pHelpText->setUnicodeStringByID(GetHashValue32("kT_MAPHELPLockedPeak3"));
        }
        if (mMapStyle < kMAPSTYLE_PAUSE_MAP)
            return;
        unsigned short title[200];
        int numEvents = kNumRaces;
        cUIText* pText = getText("SP_InfoLabelTitle");
        int numRaces = 0;
        unsigned short* format = SSXApp->getFELocale()->getString("kT_CMNPeakNumGoals");
        sprintf1(title, format, peak + 1);
        pText->setUnicodeString(title);
        if (peak == kPEAK_3)
            numEvents = kNumRacesPeak3;
        for (int k = 0; k < numEvents; k++) {
            tMapLocation mapLocation = kPeakRaceLocations[peak][k];
            if (pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location) != kMEDAL_NONE)
                numRaces++;
        }
        char text[32];
        pText = getText("SP_RaceGoal");
        sprintf(text, "%d / %d", numRaces, numEvents);
        pText->setAsciiString(text);
        if (numRaces >= numEvents)
            mpUIState->showObjSafe("SP_Racecheck");
        else
            mpUIState->hideObjSafe("SP_Racecheck");
        int numFreestyle = 0;
        for (int k = 0; k < kNumFreestyle; k++) {
            tMapLocation mapLocation = kPeakFreestyleLocations[peak][k];
            if (pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location) != kMEDAL_NONE)
                numFreestyle++;
        }
        pText = getText("SP_FreestyleGoal");
        sprintf(text, "%d / 5", numFreestyle);
        pText->setAsciiString(text);
        if (numFreestyle >= kNumFreestyle)
            mpUIState->showObjSafe("SP_Freestylecheck");
        else
            mpUIState->hideObjSafe("SP_Freestylecheck");
        int numFreeride = 0;
        if (pMissionInt->getNumberCompletedMissionsOnPeak(
                peak) >= pRewardInt->getChallengesMedalTarget(peak, kMEDAL_BRONZE))
            numFreeride++;
        if (pMissionInt->getCurrentCollectForPeak(
                0, peak) >= pRewardInt->getCollectibleMedalTarget(peak, kMEDAL_BRONZE))
            numFreeride++;
        pText = getText("SP_FreerideGoal");
        sprintf(text, "%d / 2", numFreeride);
        pText->setAsciiString(text);
        if (numFreeride >= 2)
            mpUIState->showObjSafe("SP_Freeridecheck");
        else
            mpUIState->hideObjSafe("SP_Freeridecheck");
        unsigned int money = pEconInt->getTotalMoneyEarned1(0);
        int numEarnings = pRewardInt->getEarningsTarget(peak) < money;
        pText = getText("SP_EarningsGoal");
        sprintf(text, "%d / 1", numEarnings);
        pText->setAsciiString(text);
        if (numEarnings > 0)
            mpUIState->showObjSafe("SP_Earningscheck");
        else
            mpUIState->hideObjSafe("SP_Earningscheck");
    } else {
        int numGold = 0;
        mpUIState->showObjSafe("SP_GameInfo");
        mpUIState->hideObjSafe("SP_Info");
        cUIText* pText = getText("SP_GameStat1Label");
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPGoldColon"));
        for (int p = 0; p < kPEAK_NUM; p++) {
            int numEvents = kNumRaces;
            if (p == kPEAK_3)
                numEvents = kNumRacesPeak3;
            for (int k = 0; k < numEvents; k++) {
                tMapLocation mapLocation = kPeakRaceLocations[p][k];
                if (!isEvent(mapLocation.gameEvent, kGAMEEVENT_RIVALTIME)
                    && !isEvent(mapLocation.gameEvent, kGAMEEVENT_TIME_PEAK1)
                    && !isEvent(mapLocation.gameEvent, kGAMEEVENT_TIME_PEAK2)
                    && !isEvent(mapLocation.gameEvent, kGAMEEVENT_TIME_PEAK3)) {
                    int medal = pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location);
                    if (medal == kMEDAL_PLATINUM || medal == kMEDAL_GOLD)
                        numGold++;
                }
            }
            for (int k = 0; k < kNumFreestyle; k++) {
                tMapLocation mapLocation = kPeakFreestyleLocations[p][k];
                if (!isEvent(mapLocation.gameEvent, kGAMEEVENT_RIVALPOINTS)
                    && !isEvent(mapLocation.gameEvent, kGAMEEVENT_POINTS_PEAK1)
                    && !isEvent(mapLocation.gameEvent, kGAMEEVENT_POINTS_PEAK2)
                    && !isEvent(mapLocation.gameEvent, kGAMEEVENT_POINTS_PEAK3)) {
                    int medal = pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location);
                    if (medal == kMEDAL_PLATINUM || medal == kMEDAL_GOLD)
                        numGold++;
                }
            }
        }
        char text[32];
        pText = getText("SP_GameStat1");
        sprintf(text, "%d / 14", numGold);
        pText->setAsciiString(text);
        if (numGold >= 14)
            mpUIState->showObjSafe("SP_GameStat1check");
        else
            mpUIState->hideObjSafe("SP_GameStat1check");
        pText = getText("SP_GameStat2");
        int numRivals = 0;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_RIVALTIME, kLOCATION_ABC1) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_TIME_PEAK1, kLOCATION_ABC1) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_RIVALPOINTS, kLOCATION_ABC1) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_POINTS_PEAK1, kLOCATION_ABC1) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_RIVALTIME, kLOCATION_DBC2) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_TIME_PEAK2, kLOCATION_DBC2) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_RIVALPOINTS, kLOCATION_DBC2) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_POINTS_PEAK2, kLOCATION_DBC2) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_RIVALTIME, kLOCATION_EBC3) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_TIME_PEAK3, kLOCATION_EBC3) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_RIVALPOINTS, kLOCATION_EBC3) != kMEDAL_NONE)
            numRivals++;
        if (pRewardInt->getTrackMedal(0, charID, kGAMEEVENT_POINTS_PEAK3, kLOCATION_EBC3) != kMEDAL_NONE)
            numRivals++;
        sprintf(text, "%d / 12", numRivals);
        pText->setAsciiString(text);
        if (numRivals >= 12)
            mpUIState->showObjSafe("SP_GameStat2check");
        else
            mpUIState->hideObjSafe("SP_GameStat2check");
        pText = getText("SP_GameStat2Label");
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPRivalChalColon"));
        int numChallenges = 0;
        int totalChallenges = 0;
        for (int p = 0; p < kPEAK_NUM; p++) {
            numChallenges += pMissionInt->getNumberCompletedMissionsOnPeak(p);
            totalChallenges += pMissionInt->getNumberMissionsOnPeak(p);
        }
        pText = getText("SP_GameStat3");
        sprintf(text, "%d / %d", numChallenges, totalChallenges);
        pText->setAsciiString(text);
        if (numChallenges >= totalChallenges)
            mpUIState->showObjSafe("SP_GameStat3check");
        else
            mpUIState->hideObjSafe("SP_GameStat3check");
        int numCollectibles = 0;
        int totalCollectibles = 0;
        for (int p = 0; p < kPEAK_NUM; p++) {
            numCollectibles += pMissionInt->getCurrentCollectForPeak(0, p);
            totalCollectibles += pMissionInt->getTotalCollectForPeak(p);
        }
        pText = getText("SP_GameStat4");
        sprintf(text, "%d / %d", numCollectibles, totalCollectibles);
        pText->setAsciiString(text);
        if (numCollectibles >= totalCollectibles)
            mpUIState->showObjSafe("SP_GameStat4check");
        else
            mpUIState->hideObjSafe("SP_GameStat4check");
        pText = getText("SP_GameStat5Label");
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPCareerHighColon"));
        int highlights = 0;
        for (int p = 0; p < 8; p++)
            highlights += pScoreInt->getCurrentHighlightLevel(p);
        sprintf(text, "%d / 24", highlights);
        getText("SP_GameStat5")->setAsciiString(text);
        if (highlights >= 24)
            mpUIState->showObjSafe("SP_GameStat5check");
        else
            mpUIState->hideObjSafe("SP_GameStat5check");
        float percent = ((float)numGold * (1.0f / 14.0f)
                            + (float)numRivals * (1.0f / 12.0f)
                            + (float)numChallenges / (float)totalChallenges
                            + (float)numCollectibles / (float)totalCollectibles
                            + (float)highlights * (1.0f / 24.0f))
                        * 20.0f;
        int percentShown = 100;
        if (percent != 100.0f) {
            percentShown = (int)percent;
            if (percent >= 99.0f)
                percentShown = 99;
        }
        pText = getText("SP_GameComplete");
        sprintf(text, "%d%%", percentShown);
        pText->setAsciiString(text);
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", getMedalStr__15cUITemplate_MAPi);
#ifdef SKIP_ASM
unsigned short* cUITemplate_MAP::getMedalStr(int medal)
{
    switch (medal) {
    case kMEDAL_PLATINUM:
    default:
        return SSXApp->getFELocale()->getString("kT_CMNPlatinum");
    case kMEDAL_GOLD:
        return SSXApp->getFELocale()->getString("kT_CMNGold");
    case kMEDAL_SILVER:
        return SSXApp->getFELocale()->getString("kT_CMNSilver");
    case kMEDAL_BRONZE:
        return SSXApp->getFELocale()->getString("kT_CMNBronze");
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupPeakGoals__15cUITemplate_MAP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_pct_S_Jam_b[];       // (a displayed text)

/**
 * The info beside a peak's four goals: ticks on those whose trophy the rider has, the paths of the goal's events on
 * the map, and what the goal under the cursor asks for: each event with its medal, the challenges and collectibles with
 * the next medal's number, or the money.
 */
void cUITemplate_MAP::setupPeakGoals()
{
    unsigned short text[200];
    char listName[32];
    cUIText* pHelpText = getText("HelpText");
    if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
        mpUIState->hideObjSafe("peakgoal emptybox3");
        mpUIState->hideObjSafe("peakgoal emptybox2");
        mpUIState->hideObjSafe("peakgoal emptybox1");
        mpUIState->hideObjSafe("peakgoal emptybox0");
    }
    mpUIState->showObjSafe("PEAKno");
    if (mMapStyle == kMAPSTYLE_FE_SELECTPEAKEVENT) {
        mpUIState->showObjSafe("fePEAKno back");
    } else {
        mpUIState->showObjSafe("pdaPEAKno back");
    }
    cUIText* pPeakName = getText("PEAKno");
    if (mPeak == kPEAK_1) {
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_Peak1name"));
    } else if (mPeak == kPEAK_2) {
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_Peak2name"));
    } else {
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_Peak3name"));
    }
    cUIText* pText;
    unsigned char goalGroup = 0;
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    cBEMissionInterface* pMissionInt = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    cBEEconInterface* pEconInt = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    int charID = cBELibrary_getCharacterID(0);
    sprintf(listName, "SPG_Peak%dGoals", mPeak + 1);
    cUIMenu* pGoalList = getMenu(listName);
    if (pGoalList)
        goalGroup = pGoalList->mScrollItemCurrent;
    if (mMapState == kMAPSTATE_SELECTGOAL) {
        char path[24];
        if (goalGroup == kMAPEVENT_RACE) {
            sprintf(path, "peak%dracegroup", mPeak + 1);
            showEventPath(path);
        } else if (goalGroup == kMAPEVENT_FREESTYLE) {
            sprintf(path, "peak%dfsgroup", mPeak + 1);
            showEventPath(path);
        } else {
            sprintf(path, "peak%dfreeridegroup", mPeak + 1);
            showEventPath(path);
        }
    }
    mpUIState->hideObjSafe("peakgoal check3");
    mpUIState->hideObjSafe("peakgoal check2");
    mpUIState->hideObjSafe("peakgoal check1");
    mpUIState->hideObjSafe("peakgoal check0");
    if (mMapStyle < kMAPSTYLE_PAUSE_MAP) {
        pHelpText->setUnicodeStringByID(GetHashValue32("kT_FEChooseModeSelEvent"));
        return;
    }
    if (pRewardInt->isTrophyOwned(0, charID, mPeak, kTROPHY_RACE))
        mpUIState->showObjSafe("peakgoal check3");
    if (pRewardInt->isTrophyOwned(0, charID, mPeak, kTROPHY_FREESTYLE))
        mpUIState->showObjSafe("peakgoal check2");
    if (pRewardInt->isTrophyOwned(0, charID, mPeak, kTROPHY_EXPLORE))
        mpUIState->showObjSafe("peakgoal check1");
    if (pRewardInt->isTrophyOwned(0, charID, mPeak, kTROPHY_EARNINGS))
        mpUIState->showObjSafe("peakgoal check0");
    switch (goalGroup) {
    case kMAPEVENT_RACE: {
        int numEvents = kNumRaces;
        pHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPGetMdlRaceRival"));
        pText = getText("SPG_EventGoalTitle");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNPeakNumRaceGoal"), mPeak + 1);
        pText->setUnicodeString(text);
        mpUIState->hideObjSafe("SPG_Event4check");
        mpUIState->hideObjSafe("SPG_Event4box");
        mpUIState->hideObjSafe("SPG_Event4");
        mpUIState->hideObjSafe("SPG_Event4back");
        if (mPeak == kPEAK_3) {
            numEvents = kNumRacesPeak3;
            mpUIState->hideObjSafe("SPG_Event3check");
            mpUIState->hideObjSafe("SPG_Event3box");
            mpUIState->hideObjSafe("SPG_Event3");
            mpUIState->hideObjSafe("SPG_Event3back");
        }
        int numDone = 0;
        for (int k = 0; k < numEvents; k++) {
            char checkName[24];
            unsigned short eventName[50];
            unsigned short medalText[50];
            tMapLocation mapLocation = kPeakRaceLocations[mPeak][k];
            if (mapLocation.useLocationAsLabel) {
                sprintf2(eventName, pNewRaceInt->getLocationName(mapLocation.location));
            } else if (strcmp(mapLocation.labelName, "")) {
                strcpy3(eventName, mapLocation.labelName);
            } else if (mapLocation.gameEvent == kGAMEEVENT_RIVALTIME) {
                unsigned short format[20];
                strcpy3(format, "%S %s");
                sprintf1(eventName, format, pNewRaceInt->getLocationName(mapLocation.location),
                         SSXApp->FELocale->getStringByHash(GetHashValue32("kT_cmnRaceCaps")));
            } else {
                strcpy1(eventName, getPeakChallengeEventName(mapLocation.gameEvent));
            }
            sprintf(checkName, "SPG_Event%dcheck", k);
            char boxName[24];
            sprintf(boxName, "SPG_Event%dbox", k);
            mpUIState->showObjSafe(boxName);
            char backName[24];
            sprintf(backName, "SPG_Event%dback", k);
            mpUIState->showObjSafe(backName);
            strcpy3(medalText, "");
            int medal = pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location);
            if (medal != kMEDAL_NONE) {
                unsigned short format[8];
                numDone++;
                strcpy3(format, "[%s]");
                sprintf1(medalText, format, getMedalStr(medal));
                mpUIState->showObjSafe(checkName);
            } else {
                mpUIState->hideObjSafe(checkName);
            }
            char rowName[24];
            sprintf(rowName, "SPG_Event%d", k);
            pText = getText(rowName);
            unsigned short format[8];
            strcpy3(format, "%s %s");
            sprintf1(text, format, eventName, medalText);
            pText->setUnicodeString(text);
        }
        pText = getText("SPG_EventGoalComp");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNNumComplete"), numDone, numEvents);
        pText->setUnicodeString(text);
        break;
    }
    case kMAPEVENT_FREESTYLE: {
        int numDone = 0;
        pHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPGetMdlFSRival"));
        pText = getText("SPG_EventGoalTitle");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNPeakNumFreestyleGoal"), mPeak + 1);
        pText->setUnicodeString(text);
        for (int k = 0; k < kNumFreestyle; k++) {
            unsigned short eventName[50];
            unsigned short medalText[50];
            tMapLocation mapLocation = kPeakFreestyleLocations[mPeak][k];
            if (mapLocation.useLocationAsLabel) {
                sprintf2(eventName, pNewRaceInt->getLocationName(mapLocation.location));
            } else if (strcmp(mapLocation.labelName, "")) {
                strcpy3(eventName, mapLocation.labelName);
            } else if (mapLocation.gameEvent == kGAMEEVENT_RIVALPOINTS) {
                unsigned short format[20];
                strcpy3(format, str_pct_S_Jam_b);
                sprintf1(eventName, format, pNewRaceInt->getLocationName(mapLocation.location));
            } else {
                strcpy1(eventName, getPeakChallengeEventName(mapLocation.gameEvent));
            }
            char checkName[24];
            sprintf(checkName, "SPG_Event%dcheck", k);
            char boxName[24];
            sprintf(boxName, "SPG_Event%dbox", k);
            mpUIState->showObjSafe(boxName);
            char backName[24];
            sprintf(backName, "SPG_Event%dback", k);
            mpUIState->showObjSafe(backName);
            strcpy3(medalText, "");
            int medal = pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location);
            char medalFmt[16];
            if (medal != kMEDAL_NONE) {
                strcpy(medalFmt, "[%s]");
                numDone++;
                sprintf2(medalText, medalFmt, getMedalStr(medal));
                mpUIState->showObjSafe(checkName);
            } else {
                mpUIState->hideObjSafe(checkName);
            }
            char rowName[24];
            sprintf(rowName, "SPG_Event%d", k);
            pText = getText(rowName);
            char format[16];
            strcpy(format, "%s %s");
            sprintf2(text, format, eventName, medalText);
            pText->setUnicodeString(text);
            pText->setVisible(1);
            char checkboxName[24];
            sprintf(checkboxName, "SPG_Event%dCheckbox", k);
            mpUIState->showObjSafe(checkboxName);
        }
        pText = getText("SPG_EventGoalComp");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNNumComplete"), numDone, kNumFreestyle);
        pText->setUnicodeString(text);
        break;
    }
    case kMAPEVENT_FREERIDE: {
        int numGoals = 0;
        int hasMedal = 0;
        pHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPGetMdlChallColl"));
        pText = getText("SPG_FreerideTitle");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNPeakFRGoals"), mPeak + 1);
        pText->setUnicodeString(text);
        int numDone = pMissionInt->getNumberCompletedMissionsOnPeak(mPeak);
        int total = pMissionInt->getNumberMissionsOnPeak(mPeak);
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNChalCompNum"), numDone, total);
        getText("SPG_ChallengesLabel")->setUnicodeString(text);
        pText = getText("SPG_ChallengesCurrent");
        if (numDone >= pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_PLATINUM)) {
            pText->setVisible(0);
            hasMedal = 1;
        } else if (numDone >= pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_GOLD)) {
            hasMedal = 1;
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNPlatinumAt"),
                     pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_PLATINUM));
            pText->setUnicodeString(text);
        } else if (numDone >= pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_SILVER)) {
            hasMedal = 1;
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNGoldAt"),
                     pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_GOLD));
            pText->setUnicodeString(text);
        } else if (numDone >= pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_BRONZE)) {
            hasMedal = 1;
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNSilverAt"),
                     pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_SILVER));
            pText->setUnicodeString(text);
        } else {
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNBronzeAt"),
                     pRewardInt->getChallengesMedalTarget(mPeak, kMEDAL_BRONZE));
            pText->setUnicodeString(text);
        }
        if (hasMedal) {
            mpUIState->showObjSafe("SPG_Challengescheck");
            numGoals++;
        } else {
            mpUIState->hideObjSafe("SPG_Challengescheck");
        }
        hasMedal = 0;
        numDone = pMissionInt->getCurrentCollectForPeak(0, mPeak);
        total = pMissionInt->getTotalCollectForPeak(mPeak);
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNColllectNum"), numDone, total);
        getText("SPG_CollectablesLabel")->setUnicodeString(text);
        pText = getText("SPG_CollectablesCurrent");
        if (numDone >= pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_PLATINUM)) {
            pText->setVisible(0);
            hasMedal = 1;
        } else if (numDone >= pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_GOLD)) {
            hasMedal = 1;
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNPlatinumAt"),
                     pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_PLATINUM));
            pText->setUnicodeString(text);
        } else if (numDone >= pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_SILVER)) {
            hasMedal = 1;
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNGoldAt"),
                     pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_GOLD));
            pText->setUnicodeString(text);
        } else if (numDone >= pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_BRONZE)) {
            hasMedal = 1;
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNSilverAt"),
                     pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_SILVER));
            pText->setUnicodeString(text);
        } else {
            sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNBronzeAt"),
                     pRewardInt->getCollectibleMedalTarget(mPeak, kMEDAL_BRONZE));
            pText->setUnicodeString(text);
        }
        if (hasMedal) {
            mpUIState->showObjSafe("SPG_Collectablescheck");
            numGoals++;
        } else {
            mpUIState->hideObjSafe("SPG_Collectablescheck");
        }
        pText = getText("SPG_FreerideComp");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNNumComplete"), numGoals, 2);
        pText->setUnicodeString(text);
        break;
    }
    case kMAPEVENT_EARNINGS: {
        unsigned short dollars[16];
        pHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPEarnCashEvChalColl"));
        pText = getText("SPG_EarningsTitle");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNPeakEarnGoal"), mPeak + 1);
        pText->setUnicodeString(text);
        pText = getText("SPG_EarningsGoal");
        int target = pRewardInt->getEarningsTarget(mPeak);
        unsigned short* format = SSXApp->getFELocale()->getString("kT_CMNEarnNum");
        strcpy3(dollars, getDollarString(target));
        sprintf1(text, format, dollars);
        pText->setUnicodeString(text);
        pText = getText("SPG_Earnings");
        int money = pEconInt->getTotalMoneyEarned1(0);
        format = SSXApp->getFELocale()->getString("kT_CMNYouEarnedNum");
        strcpy3(dollars, getDollarString(money));
        sprintf1(text, format, dollars);
        pText->setUnicodeString(text);
        int hasMedal;
        if (target > money)
            hasMedal = 0;
        else
            hasMedal = 1;
        pText = getText("SPG_EarningsComp");
        sprintf1(text, SSXApp->getFELocale()->getString("kT_CMNNumComplete"), hasMedal, 1);
        pText->setUnicodeString(text);
        if (hasMedal > 0)
            mpUIState->showObjSafe("SPG_Earningscheck");
        else
            mpUIState->hideObjSafe("SPG_Earningscheck");
        break;
    }
    }
}
#endif

#ifdef SKIP_ASM
// The names of the ways down on the map (names ours): all of a peak's, and those that belong to its race and freestyle
// events. The tables stand with retail's data; the function copies them first, as it would local arrays.
// (Those of two are arrays of one table: with its size known, the compiler would reach it another way.)
template <int N> struct tPathNames {
    char* name[N];
};
extern tPathNames<6> kPeak1Paths;                 // abc1, ass1, ara1, aba1, bra0, bhp1
extern tPathNames<6> kPeak2Paths;                 // cra3, cba2, chp2, dbc2, dss2, dra4
extern tPathNames<5> kPeak3Paths;                 // ebc3, era5, eba3, ehp3, ess3
extern tPathNames<3> kPeak1RacePath;              // abc1, ara1, bra0
extern tPathNames<2> kPeak1FreestylePath[];       // abc1, ass1
extern tPathNames<2> kPeak2RacePath[];            // dbc2, dra4
extern tPathNames<2> kPeak2FreestylePath[];       // dbc2, dss2
extern tPathNames<2> kPeak3RacePath[];            // ebc3, era5
extern tPathNames<2> kPeak3FreestylePath[];       // ebc3, ess3
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", showEventPath__15cUITemplate_MAPPc);
#ifdef SKIP_ASM
/**
 * Shows an event's way down the peak in red, the others in orange. @p pathName is a path, or a group of them
 * ("peak1racepath", the way of a peak's own race, "peak1racegroup", all the races of the list).
 */
void cUITemplate_MAP::showEventPath(char* pathName)
{
    // A byte of a colour as a float. Not the same as n / 255.0f, which differs in the last bit for these.
    const float kByteToColour = 1.0f / 255.0f;
    tARGB onColour(1.0f, 227.0f * kByteToColour, 42.0f * kByteToColour, 9.0f * kByteToColour);
    tARGB offColour(1.0f, 222.0f * kByteToColour, 132.0f * kByteToColour, 34.0f * kByteToColour);
    tPathNames<6> peak1Paths = kPeak1Paths;
    tPathNames<6> peak2Paths = kPeak2Paths;
    tPathNames<5> peak3Paths = kPeak3Paths;
    tPathNames<3> peak1RacePath = kPeak1RacePath;
    tPathNames<2> peak1FreestylePath = kPeak1FreestylePath[0];
    tPathNames<2> peak2RacePath = kPeak2RacePath[0];
    tPathNames<2> peak2FreestylePath = kPeak2FreestylePath[0];
    tPathNames<2> peak3RacePath = kPeak3RacePath[0];
    tPathNames<2> peak3FreestylePath = kPeak3FreestylePath[0];
    cUIThing* pPath;

    if (getWidget(pathName) != 0 || strcmp(pathName, "") == 0) {
        switch (mPeak) {
        case kPEAK_1:
            for (int i = 0; i < 6; i++) {
                pPath = getWidget(peak1Paths.name[i]);
                if (pPath != 0) {
                    if (strcmp(peak1Paths.name[i], pathName) == 0)
                        pPath->setColour(onColour);
                    else
                        pPath->setColour(offColour);
                }
            }
            break;
        case kPEAK_2:
            for (int i = 0; i < 6; i++) {
                pPath = getWidget(peak2Paths.name[i]);
                if (pPath != 0) {
                    if (strcmp(peak2Paths.name[i], pathName) == 0)
                        pPath->setColour(onColour);
                    else
                        pPath->setColour(offColour);
                }
            }
            break;
        case kPEAK_3:
            for (int i = 0; i < 5; i++) {
                pPath = getWidget(peak3Paths.name[i]);
                if (pPath != 0) {
                    if (strcmp(peak3Paths.name[i], pathName) == 0)
                        pPath->setColour(onColour);
                    else
                        pPath->setColour(offColour);
                }
            }
            break;
        }
    } else if (strcmp(pathName, "peak1racepath") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak1Paths.name[i]);
            if (pPath != 0) {
                pPath->setColour(offColour);
                for (int j = 0; j < 3; j++) {
                    if (strcmp(peak1Paths.name[i], peak1RacePath.name[j]) == 0)
                        pPath->setColour(onColour);
                }
            }
        }
    } else if (strcmp(pathName, "peak1fspath") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak1Paths.name[i]);
            if (pPath != 0) {
                pPath->setColour(offColour);
                for (int j = 0; j < 2; j++) {
                    if (strcmp(peak1Paths.name[i], peak1FreestylePath.name[j]) == 0)
                        pPath->setColour(onColour);
                }
            }
        }
    } else if (strcmp(pathName, "peak2racepath") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak2Paths.name[i]);
            if (pPath != 0) {
                pPath->setColour(offColour);
                for (int j = 0; j < 2; j++) {
                    if (strcmp(peak2Paths.name[i], peak2RacePath.name[j]) == 0)
                        pPath->setColour(onColour);
                }
            }
        }
    } else if (strcmp(pathName, "peak2fspath") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak2Paths.name[i]);
            if (pPath != 0) {
                pPath->setColour(offColour);
                for (int j = 0; j < 2; j++) {
                    if (strcmp(peak2Paths.name[i], peak2FreestylePath.name[j]) == 0)
                        pPath->setColour(onColour);
                }
            }
        }
    } else if (strcmp(pathName, "peak3racepath") == 0) {
        for (int i = 0; i < 5; i++) {
            pPath = getWidget(peak3Paths.name[i]);
            if (pPath != 0) {
                pPath->setColour(offColour);
                for (int j = 0; j < 2; j++) {
                    if (strcmp(peak3Paths.name[i], peak3RacePath.name[j]) == 0)
                        pPath->setColour(onColour);
                }
            }
        }
    } else if (strcmp(pathName, "peak3fspath") == 0) {
        for (int i = 0; i < 5; i++) {
            pPath = getWidget(peak3Paths.name[i]);
            if (pPath != 0) {
                pPath->setColour(offColour);
                for (int j = 0; j < 2; j++) {
                    if (strcmp(peak3Paths.name[i], peak3FreestylePath.name[j]) == 0)
                        pPath->setColour(onColour);
                }
            }
        }
    } else if (strcmp(pathName, "peak1racegroup") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak1Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(offColour);
        }
        for (int i = 0; i < 3; i++) {
            pPath = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(kPeakRaceLocations[0][i].pathName));
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak1fsgroup") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak1Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(offColour);
        }
        for (int i = 0; i < 4; i++) {
            pPath = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(kPeakFreestyleLocations[0][i].pathName));
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak1freeridegroup") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak1Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak2racegroup") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak2Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(offColour);
        }
        for (int i = 0; i < 3; i++) {
            pPath = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(kPeakRaceLocations[1][i].pathName));
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak2fsgroup") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak2Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(offColour);
        }
        for (int i = 0; i < 4; i++) {
            pPath = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(kPeakFreestyleLocations[1][i].pathName));
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak2freeridegroup") == 0) {
        for (int i = 0; i < 6; i++) {
            pPath = getWidget(peak2Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak3racegroup") == 0) {
        for (int i = 0; i < 5; i++) {
            pPath = getWidget(peak3Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(offColour);
        }
        for (int i = 0; i < 2; i++) {
            pPath = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(kPeakRaceLocations[2][i].pathName));
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak3fsgroup") == 0) {
        for (int i = 0; i < 5; i++) {
            pPath = getWidget(peak3Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(offColour);
        }
        for (int i = 0; i < 4; i++) {
            pPath = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(kPeakFreestyleLocations[2][i].pathName));
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    } else if (strcmp(pathName, "peak3freeridegroup") == 0) {
        for (int i = 0; i < 5; i++) {
            pPath = getWidget(peak3Paths.name[i]);
            if (pPath != 0)
                pPath->setColour(onColour);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", setupLocationInfo__15cUITemplate_MAP);
#ifdef SKIP_ASM
/**
 * The info beside a peak's events: ticks, and for the one under the cursor its name and kind, what unlocks it, its way
 * down the map, and the rider's medal and best result (in a free ride the collectibles and the challenges).
 */
void cUITemplate_MAP::setupLocationInfo()
{
    char buf[200];
    tMapLocation mapLocation;
    char name[32];
    cUIText* pHelpText = getText("HelpText");
    if (mMapState == kMAPSTATE_SELECTLOCATION)
        pHelpText->setVisible(1);
    cBEMissionInterface* pMissionInt = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    cBEScoreInterface* pScoreInt = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    int charID = cBELibrary_getCharacterID(0);
    if (mTransportPopupActive != 0) {
        mpUIState->hideObjSafe("Peak Locations Art");
        mpUIState->hideObjSafe("ehl");
    } else {
        mpUIState->showObjSafe("Peak Locations Art");
        mpUIState->showObjSafe("ehl");
    }
    if (mMapState == kMAPSTATE_SELECTLOCATION) {
        mpUIState->showObjSafe("PEAKno");
        if (mMapStyle == kMAPSTYLE_FE_SELECTPEAKEVENT)
            mpUIState->showObjSafe("fePEAKno back");
        else
            mpUIState->showObjSafe("pdaPEAKno back");
    }
    cUIText* pPeakName = getText("PEAKno");
    mapLocation = kPeakRaceLocations[0][0];
    int row = 0;
    switch (mSelectedEvent) {
    case kMAPEVENT_RACE: {
        sprintf(name, "Peak%dRaceLocations", mPeak + 1);
        row = getMenu(name)->mScrollItemCurrent;
        mapLocation = kPeakRaceLocations[mPeak][row];
        int n = kNumRaces;
        if (mPeak == kPEAK_3)
            n = kNumRacesPeak3;
        for (int i = 0; i < kNumFreeride; i++) {
            if (i < n && mMapStyle >= kMAPSTYLE_PAUSE_MAP) {
                sprintf(buf, "SE_box%d", i);
                mpUIState->showObjSafe(buf);
                sprintf(buf, "SE_check%d", i);
                if (mbLocationEventCompleted[mPeak][mSelectedEvent][i] != 0)
                    mpUIState->showObjSafe(buf);
                else
                    mpUIState->hideObjSafe(buf);
            } else {
                sprintf(buf, "SE_box%d", i);
                mpUIState->hideObjSafe(buf);
                sprintf(buf, "SE_check%d", i);
                mpUIState->hideObjSafe(buf);
            }
        }
        break;
    }
    case kMAPEVENT_FREESTYLE: {
        sprintf(name, "Peak%dFreestyleLocations", mPeak + 1);
        row = getMenu(name)->mScrollItemCurrent;
        mapLocation = kPeakFreestyleLocations[mPeak][row];
        for (int i = 0; i < kNumFreeride; i++) {
            if (i < kNumFreestyle && mMapStyle >= kMAPSTYLE_PAUSE_MAP) {
                sprintf(buf, "SE_box%d", i);
                mpUIState->showObjSafe(buf);
                sprintf(buf, "SE_check%d", i);
                if (mbLocationEventCompleted[mPeak][mSelectedEvent][i] != 0)
                    mpUIState->showObjSafe(buf);
                else
                    mpUIState->hideObjSafe(buf);
            } else {
                sprintf(buf, "SE_box%d", i);
                mpUIState->hideObjSafe(buf);
                sprintf(buf, "SE_check%d", i);
                mpUIState->hideObjSafe(buf);
            }
        }
        break;
    }
    case kMAPEVENT_FREERIDE: {
        char buf2[32];
        sprintf(name, "Peak%dFreerideLocations", mPeak + 1);
        row = getMenu(name)->mScrollItemCurrent;
        mapLocation = kPeakFreerideLocations[mPeak][row];
        for (int i = 0; i < kNumFreeride; i++) {
            sprintf(buf2, "SE_check%d", i);
            mpUIState->hideObjSafe(buf2);
            sprintf(buf2, "SE_box%d", i);
            mpUIState->hideObjSafe(buf2);
        }
        break;
    }
    }
    cUIText* pText = getText("SE_Run");
    pText->setAsciiString(pNewRaceInt->getLocationName(mapLocation.location));
    pText = getText("SE_Event");
    int event = mapLocation.gameEvent;
    if (mapLocation.location >= kLOCATION_HUB_A && mapLocation.location <= kLOCATION_HUB_E) {
        event = kGAMEEVENT_FREERIDE;
        if (mMapState == kMAPSTATE_SELECTLOCATION)
            pHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPStations"));
    } else {
        if (strcmp(mapLocation.eventDescriptionStr, "") != 0) {
            if (mMapState == kMAPSTATE_SELECTLOCATION)
                pHelpText->setUnicodeStringByID(GetHashValue32(mapLocation.eventDescriptionStr));
        } else if (mapLocation.gameEvent == kGAMEEVENT_RIVALTIME) {
            if (mbLocationUnlocked[mPeak][mSelectedEvent][row] != 0)
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPChalAvail"));
            else
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPLockCompRace"));
        } else if (mapLocation.gameEvent == kGAMEEVENT_RIVALPOINTS) {
            if (mbLocationUnlocked[mPeak][mSelectedEvent][row] != 0)
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPChalAvail"));
            else
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPLockCompFree"));
        } else if (mapLocation.gameEvent >= kGAMEEVENT_TIME_PEAK1 && mapLocation.gameEvent <= kGAMEEVENT_TIME_PEAK3) {
            if (mbLocationUnlocked[mPeak][mSelectedEvent][row] != 0) {
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPChalAvail"));
            } else {
                unsigned short fmt[16];
                unsigned short part[304];
                unsigned short pre[304];
                unsigned short line[304];
                strcpy3(fmt, "%S");
                sprintf1(part, fmt, pNewRaceInt->getLocationName(mapLocation.location));
                strcpy1(pre, SSXApp->getFELocale()->getString("kT_HELPLockCompEvent"));
                sprintf1(line, pre, part);
                pHelpText->setUnicodeStringWrap(line);
            }
        } else if (mapLocation.gameEvent >= kGAMEEVENT_POINTS_PEAK1
                   && mapLocation.gameEvent <= kGAMEEVENT_POINTS_PEAK3) {
            if (mbLocationUnlocked[mPeak][mSelectedEvent][row] != 0) {
                pHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPChalAvail"));
            } else {
                unsigned short part[304];
                unsigned short fmt[16];
                unsigned short pre[312];
                unsigned short line[304];
                strcpy3(fmt, str_pct_S_Jam_b);
                sprintf1(part, fmt, pNewRaceInt->getLocationName(mapLocation.location));
                strcpy1(pre, SSXApp->getFELocale()->getString("kT_HELPLockCompEvent"));
                sprintf1(line, pre, part);
                pHelpText->setUnicodeStringWrap(line);
            }
        }
        if (event == kGAMEEVENT_FREERIDE)
            event = pNewRaceInt->getLocationDefaultGameEvent(mapLocation.location);
    }
    switch (event) {
    case kGAMEEVENT_RACE:
        pText->setUnicodeStringByID(GetHashValue32("kT_cmnRaceCaps"));
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_cmnRaceCaps"));
        break;
    case kGAMEEVENT_SLOPESTYLE:
        pText->setUnicodeStringByID(GetHashValue32("kT_cmnSlopeCaps"));
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_cmnSlopeCaps"));
        break;
    case kGAMEEVENT_BIGAIR:
        pText->setUnicodeStringByID(GetHashValue32("kT_cmnBigAirCaps"));
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_cmnBigAirCaps"));
        break;
    case kGAMEEVENT_SUPERPIPE:
        pText->setUnicodeStringByID(GetHashValue32("kT_CMNSuperpipe"));
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_CMNSuperpipe"));
        break;
    case kGAMEEVENT_RIVALTIME:
    case kGAMEEVENT_RIVALPOINTS:
        pText->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
        pPeakName->setAsciiString("Rival");
        break;
    case kGAMEEVENT_TIME_PEAK1:
    case kGAMEEVENT_TIME_PEAK2:
    case kGAMEEVENT_TIME_PEAK3:
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPChal10"));
        pPeakName->setAsciiString("Rival");
        break;
    case kGAMEEVENT_POINTS_PEAK1:
    case kGAMEEVENT_POINTS_PEAK2:
    case kGAMEEVENT_POINTS_PEAK3:
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPChal9"));
        pPeakName->setAsciiString("Rival");
        break;
    case kGAMEEVENT_FREERIDE:
        pText->setUnicodeStringByID(GetHashValue32("kT_CMNStateFreeRide"));
        pPeakName->setUnicodeStringByID(GetHashValue32("kT_CMNStateFreeRide"));
        break;
    }
    if (mMapState == kMAPSTATE_SELECTLOCATION)
        showEventPath(mapLocation.pathName);
    if (mSelectedEvent == kMAPEVENT_FREERIDE) {
        pText = getText("SE_Data1Label");
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPCollectibles"));
        pText = getText("SE_Data1");
        sprintf(buf, "%d / %d", pMissionInt->getCurrentCollectForSection(0, mapLocation.location),
                pMissionInt->getTotalCollectForSection(mapLocation.location));
        pText->setAsciiString(buf);
        pText = getText("SE_Data2Label");
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPBigChallenges"));
        pText = getText("SE_Data2");
        sprintf(buf, "%d / %d", pMissionInt->getNumberCompletedMissionsOnTrack(mapLocation.location),
                pMissionInt->getNumberMissionsOnTrack(mapLocation.location));
        pText->setAsciiString(buf);
        if (pMissionInt->getNumberMissionsOnTrack(mapLocation.location) == 0)
            pText->setAsciiString("N/A");
    } else {
        mpUIState->showObjSafe("SE_Data1Label");
        mpUIState->showObjSafe("SE_Data1");
        pText = getText("SE_Data1Label");
        pText->setUnicodeStringByID(GetHashValue32("kT_MAPMedal"));
        int medal = pRewardInt->getTrackMedal(0, charID, mapLocation.gameEvent, mapLocation.location);
        pText = getText("SE_Data1");
        if (medal != kMEDAL_NONE)
            pText->setUnicodeString(getMedalStr(medal));
        else
            pText->setUnicodeStringByID(GetHashValue32("kT_CMNNoMedal"));
        cUIText* pLabel = getText("SE_Data2Label");
        cUIText* pValue = getText("SE_Data2");
        if (mSelectedEvent == kMAPEVENT_RACE) {
            pLabel->setUnicodeStringByID(GetHashValue32("kT_CMNTopTime"));
            int best = pScoreInt->getHighScore(0, mapLocation.location, mapLocation.gameEvent);
            pValue->setAsciiString(formatMinutesSeconds(best));
            if (best == 0)
                pValue->setAsciiString("-");
        } else {
            pLabel->setUnicodeStringByID(GetHashValue32("kT_CMNTopScore"));
            int best = pScoreInt->getHighScore(0, mapLocation.location, mapLocation.gameEvent);
            char num[32];
            sprintf(num, "%d", best);
            pValue->setAsciiString(num);
            if (best == 0)
                pValue->setAsciiString("-");
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", cUITemplate_MAP_setWidgetHiliteColor);
#ifdef SKIP_ASM
void cUITemplate_MAP::setWidgetHiliteColor(cUIText* pText, int unlocked)
{
    if (pText != 0) {
        if (unlocked)
            pText->setColour(kMAPCOLOR_HIGHLIGHTED);
        else
            pText->setColour(kMAPCOLOR_HIGHLIGHTED_LOCKED);
    }
}
#endif

//100%
INCLUDE_ASM("fe/uitemplatemap", cUITemplate_MAP_setWidgetUnHiliteColor);
#ifdef SKIP_ASM
void cUITemplate_MAP::setWidgetUnHiliteColor(cUIText* pText, int unlocked)
{
    if (pText != 0) {
        if (unlocked)
            pText->setColour(kMAPCOLOR_REGULAR);
        else
            pText->setColour(kMAPCOLOR_REGULAR_LOCKED);
    }
}
#endif
