#include "common.h"
#include "ui/uitext.h"
#include "be/bedbprofile.h"
#include "sound/ssxaudio.h"
#include "fe/uistatebuypopup.h"
#include "ui/uimenu.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "ui/uiscreen.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "fe/fecustom.h"
#include "ai/ridermetrix.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "fe/festatecharequip.h"
#include "fe/festaterewards.h"
#include "fe/ovstatemap.h"
#include "libc.h"
#include "seg/libgcc.h"
#include "sound/audiointerface.h"

#ifdef SKIP_ASM
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", __19cFEStateCareerStatsP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs a career-stats state.
 *
 * Runs the cUIState constructor cUIState_cUIState with @p engine, stores cFEStateCareerStats_vtbl, sets the state id
 * (+0xC) to 42 and the user (+0x44) to 0, and copies player 0's control mask from the custom interface
 * (cFECustom::getPlayerCtrlMask) into +0x15, without checking that the interface exists.
 *
 * @param engine  the UI engine
 */
cFEStateCareerStats::cFEStateCareerStats(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 42;
    mUserNum = 0;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", onCreateScreen__19cFEStateCareerStats);
#ifdef SKIP_ASM
extern "C" void initTotalEventMedal__19cFEStateCareerStats(cFEStateCareerStats* self);
extern "C" void setupLayout__19cFEStateCareerStats(cFEStateCareerStats* self);

/**
 * Opens the career-stats screen ("35car_stat") on its highlights page and counts the event medals.
 *
 * Keeps the screen at 0x40, clears the scroll positions, event totals and medal bit masks (0x4C to 0x74) and
 * the page (0x48), then runs cFEStateCareerStats::initTotalEventMedal() (probably On Tour initTotalEventMedal), cFEStateCareerStats::setupLayout() (shows
 * the page's group, probably setupLayout) and switches the front-end sound-bank mode to 8.
 */
void cFEStateCareerStats::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("35car_stat"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mTopHighlightNumber = 0;
    mTopRaceEvent = 0;
    mTopFreestyleEvent = 0;
    mTotalRaceEvent = 0;
    mTotalOwnedRaceEvent = 0;
    mbitOpenedRace = (unsigned int)0;
    mbitOwnedRaceMedal = (unsigned int)0;
    mTotalFreestyleEvent = 0;
    mbitOwnedFSMedal = (unsigned int)0;
    mTotalOwnedFSEvent = 0;
    mbitOpenedFS = (unsigned int)0;
    mStatsState = 0;
    initTotalEventMedal();
    setupLayout();
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(8);
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", onGainTransition__19cFEStateCareerStatsb);
#ifdef SKIP_ASM
extern "C" void setupHighlightsList__19cFEStateCareerStats(cFEStateCareerStats* self);

/**
 * Builds the highlights list when the career-stats state's gain transition starts.
 *
 * Calls cFEStateCareerStats::setupHighlightsList() only when @p on is nonzero, and returns 0 like the base
 * cUIState::onGainTransition().
 *
 * @param on  the state's first-time flag as passed by the state stack; nonzero on the transition's first call
 * @return always 0
 */
bool cFEStateCareerStats::onGainTransition(bool on)
{
    if (on != 0) {
        setupHighlightsList();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", onGainFocus__19cFEStateCareerStatsP8cUIState);
#ifdef SKIP_ASM
extern "C" void setupMenuFocus__19cFEStateCareerStatsi(cFEStateCareerStats* self, int focus);

/**
 * Gives the career-stats state focus and re-applies the focus of its current menu.
 *
 * Runs the base cFEState::onGainFocus(), then cFEStateCareerStats::setupMenuFocus() with the menu index kept at
 * 0x48.
 *
 * @param pPrevState  the state that had focus before, passed on to cFEState::onGainFocus()
 */
void cFEStateCareerStats::onGainFocus(cUIState* pPrevState)
{
    cFEState::onGainFocus(pPrevState);
    setupMenuFocus(mStatsState);
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", onWidgetMenu__19cFEStateCareerStatsP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the career-stats menu's events: 0x100 for next, option and misc (6, 8, 9), 0x101 for the rest.
 *
 * cUIMenu::onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param Event  the menu event
 * @return 0x100 for kONNEXT, kONOPTION and kONMISC, otherwise 0x101
 */
int cFEStateCareerStats::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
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
INCLUDE_ASM("fe/festatecareerstats", onWidgetEvent__19cFEStateCareerStatsP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Leaves the career-stats screen on back, pushing the state the engine's custom interface gives.
 *
 * Only kONPREV does anything: getPrevState (vtable slot 5 of the custom interface) is asked with the widget's
 * misc data, and a returned state is pushed on the state stack.
 *
 * @param item  the widget that sent the event; nothing happens when null
 * @param msg  the widget event (6 back; 5 accept is ignored)
 */
void cFEStateCareerStats::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        break;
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
INCLUDE_ASM("fe/festatecareerstats", onInputBegin__19cFEStateCareerStatsP8cUIInput);
#ifdef SKIP_ASM
extern "C" void setupRacePlatinumMedalsList__19cFEStateCareerStats(cFEStateCareerStats* self);
extern "C" void setupFSPlatinumMedalsList__19cFEStateCareerStats(cFEStateCareerStats* self);

static inline void playFrame_56C8(cFEStateCareerStats* s, char* name)
{
    unsigned short frame = s->mpScreen->getFrameByLabel(GetHashValue32(name));
    if (frame != cUIScreen::kNoFrame)
        s->mpScreen->playFrame(frame, 1);
}

/**
 * Pages through the career stats with left and right and scrolls the current page's list with up and down.
 *
 * Left and right (input slots 19 and 20) step the page (0x48) through 0-3 with wrap, play "hll" or "hlr" and
 * refresh the focus and layout. Up and down (slots 17 and 18) move the highlights list (0x4C; 3 of 24 rows
 * shown) on page 0 and the race (0x50) and freestyle (0x54) platinum lists (5 rows shown of the totals at
 * 0x58 and 0x68) on pages 1 and 2, playing the list's "up" or "down" frame. The UI sound is always played at
 * the end: 1 for a page change, 2 for a scroll, 4 at a list end, 0 for nothing.
 *
 * @param w  the controller input (cUIInput)
 * @return 1 when a key changed the page or a list, otherwise 0
 */
bool cFEStateCareerStats::onInputBegin(cUIInput* w)
{
    int msg = 0;
    int handled = 0;
    if (w->isLeft()) {
        playFrame_56C8((this), "hll");
        msg = 1;
        handled = 1;
        if (--mStatsState < 0) {
            mStatsState = cFEStateCareerStats::kCareerStats_RidersBest;
        }
    } else if (w->isRight()) {
        playFrame_56C8((this), "hlr");
        msg = 1;
        handled = 1;
        if (++mStatsState >= 4) {
            mStatsState = 0;
        }
    }
    if (handled) {
        setupMenuFocus(mStatsState);
        setupLayout();
    }
    if (mStatsState == cFEStateCareerStats::kCareerStats_Highlights) {
        if (w->isUp()) {
            if (mTopHighlightNumber > 0) {
                mTopHighlightNumber--;
                setupHighlightsList();
                handled = 1;
                playFrame_56C8((this), "high up");
                msg = 2;
            } else {
                msg = 4;
            }
        } else if (w->isDown()) {
            if (mTopHighlightNumber + 3 < 0x18) {
                mTopHighlightNumber++;
                setupHighlightsList();
                handled = 1;
                playFrame_56C8((this), "high down");
                msg = 2;
            } else {
                msg = 4;
            }
        }
    } else if (mStatsState == cFEStateCareerStats::kCareerStats_Race_PlatMedals) {
        if (w->isUp()) {
            if (mTopRaceEvent > 0) {
                mTopRaceEvent--;
                setupRacePlatinumMedalsList();
                handled = 1;
                playFrame_56C8((this), "race up");
                msg = 2;
            } else {
                msg = 4;
            }
        } else if (w->isDown()) {
            if (mTopRaceEvent + 5 < mTotalRaceEvent) {
                handled = 1;
                mTopRaceEvent++;
                setupRacePlatinumMedalsList();
                playFrame_56C8((this), "race down");
                msg = 2;
            } else {
                msg = 4;
            }
        }
    } else if (mStatsState == cFEStateCareerStats::kCareerStats_FS_PlatMedals) {
        if (w->isUp()) {
            if (mTopFreestyleEvent > 0) {
                mTopFreestyleEvent--;
                setupFSPlatinumMedalsList();
                handled = 1;
                playFrame_56C8((this), "free up");
                msg = 2;
            } else {
                msg = 4;
            }
        } else if (w->isDown()) {
            if (mTopFreestyleEvent + 5 < mTotalFreestyleEvent) {
                handled = 1;
                mTopFreestyleEvent++;
                setupFSPlatinumMedalsList();
                playFrame_56C8((this), "free down");
                msg = 2;
            } else {
                msg = 4;
            }
        }
    }
    cUISoundInterface* sound = mpEngine->mpSound;
    if (sound == 0)
        sound = &gUISoundNull;
    if (sound != 0)
        sound->playSound(msg);
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setupLayout__19cFEStateCareerStats);
#ifdef SKIP_ASM
/**
 * Shows the career-stats page chosen by the page index (+0x48).
 *
 * Hides "highlights", "race_platinum", "freestyle_platinum" and "ridersbest", then shows page 0, 1, 2 or 3 of those.
 * The "horizontal_dash_b" and "vertical_dash_b" lines are shown (vtable entry 9) except on pages 0 and 3.
 */
void cFEStateCareerStats::setupLayout()
{
    hideObjSafe("highlights");
    hideObjSafe("race_platinum");
    hideObjSafe("freestyle_platinum");
    hideObjSafe("ridersbest");
    int show = 1;
    switch (mStatsState) {
    case kCareerStats_Highlights:
        showObjSafe("highlights");
        show = 0;
        break;
    case kCareerStats_Race_PlatMedals:
        showObjSafe("race_platinum");
        break;
    case kCareerStats_FS_PlatMedals:
        showObjSafe("freestyle_platinum");
        break;
    case kCareerStats_RidersBest:
        showObjSafe("ridersbest");
        show = 0;
        break;
    }
    cUIThing* dashObj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("horizontal dash"));
    if (((char*)dashObj) != 0) {
        dashObj->setVisible(show);
    }
    dashObj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("vertical dash"));
    if (((char*)dashObj) != 0) {
        dashObj->setVisible(show);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setupMenuFocus__19cFEStateCareerStatsi);
#ifdef SKIP_ASM
extern "C" void setupRidersBest__19cFEStateCareerStats(cFEStateCareerStats* self);

/**
 * Switches the career stats to a page: focuses that page's dummy menu and fills its list.
 *
 * Stores @p menu at 0x48 (On Tour mStatsState), unfocuses "highlightsMenu", "race_platinumdummyMenu",
 * "fs_platinumdummyMenu" and "ridersbestDummyMenu" (setFocus, vtable slot 7), then focuses the page's one
 * without a null check and runs setupHighlightsList(), cFEStateCareerStats::setupRacePlatinumMedalsList() or cFEStateCareerStats::setupFSPlatinumMedalsList() (probably the race
 * and freestyle platinum-medal lists) or setupRidersBest().
 *
 * @param menu  the page: kCareerStats_Highlights, _Race_PlatMedals, _FS_PlatMedals or _RidersBest
 */
void cFEStateCareerStats::setupMenuFocus(int menu)
{
    mStatsState = menu;
    cUIThing* menuTab0 = mpScreen->getObjectByHashName(GetHashValue32("highlightsMenu"));
    if (menuTab0 != 0)
        menuTab0->setFocus(0);
    cUIThing* menuTab1 = mpScreen->getObjectByHashName(GetHashValue32("race_platinumdummyMenu"));
    if (menuTab1 != 0)
        menuTab1->setFocus(0);
    cUIThing* menuTab2 = mpScreen->getObjectByHashName(GetHashValue32("fs_platinumdummyMenu"));
    if (menuTab2 != 0)
        menuTab2->setFocus(0);
    cUIThing* menuTab3 = mpScreen->getObjectByHashName(GetHashValue32("ridersbestDummyMenu"));
    if (menuTab3 != 0)
        menuTab3->setFocus(0);
    switch (mStatsState) {
    case kCareerStats_Highlights:
        menuTab0->setFocus(1);
        setupHighlightsList();
        break;
    case kCareerStats_Race_PlatMedals:
        menuTab1->setFocus(1);
        setupRacePlatinumMedalsList();
        break;
    case kCareerStats_FS_PlatMedals:
        menuTab2->setFocus(1);
        setupFSPlatinumMedalsList();
        break;
    case kCareerStats_RidersBest:
        menuTab3->setFocus(1);
        setupRidersBest();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setupHighlightsList__19cFEStateCareerStats);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void MEM_fill(void* dst, int c, int n);
struct sTrickId;
extern char str_pct_s_Monster_Trick[];

struct sTrickId5DA0 {
    ulong rest : 59;
    ulong type : 5;
};

union uTrickBuf5DA0 {
    char str[32];
    sTrickId5DA0 id;
};


/**
 * Fills the three visible rows of the career highlights list from the current scroll position.
 *
 * The list has 24 highlights, 3 tiers in each of 8 categories. Shows "HL_arrowup" when scrolled down and
 * "HL_arrowdown" while rows remain below. Each row gets the highlight's text, a check mark or empty check box
 * from the score interface's current highlight level, "<trick> Monster Trick", and the monster-trick requirement
 * once the tier is reached ("kT_FEUnlockMonsterTrick" before that).
 *
 */
void cFEStateCareerStats::setupHighlightsList()
{
    cFEStateCareerStats* self = this;
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    if (self->mTopHighlightNumber > 0) {
        self->showObjSafe("HL_arrowup");
    } else {
        self->hideObjSafe("HL_arrowup");
    }
    if (self->mTopHighlightNumber + 3 < 0x18) {
        self->showObjSafe("HL_arrowdown");
    } else {
        self->hideObjSafe("HL_arrowdown");
    }
    char name[32];
    uTrickBuf5DA0 trickBuf;
    char onName[32];
    char offName[32];
    char trick[112];
    char text[112];
    for (int i = 0; i < 3; i++) {
        int idx = i + self->mTopHighlightNumber;
        int level = idx / 3;
        int sub = idx % 3;
        sprintf(name, "hl%d", i + 1);
        int done = 0;
        cUIText* textObj = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0) {
            sprintf(trickBuf.str, "%s%d", cFEStateCareerStats::highlightTextIdTable[level], sub + 1);
            textObj->setUnicodeStringByID(GetHashValue32(trickBuf.str));
            sprintf(onName, "checkmark%d", i + 1);
            sprintf(offName, "checkbox%d", i + 1);
            if (sub < score->getCurrentHighlightLevel(level)) {
                self->showObjSafe(onName);
                done = 1;
                self->hideObjSafe(offName);
            } else {
                self->hideObjSafe(onName);
                self->showObjSafe(offName);
            }
        }
        sprintf(name, "hlsec%d", i + 1);
        textObj = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0) {
            MEM_fill(&trickBuf, 0, 8);
            trickBuf.id.type = cFEStateCareerStats::highlightTrickTypeTable[idx];
            gGenTrickName(trick, (const tTrickNameDef*)&trickBuf.id, 100);
            sprintf(text, str_pct_s_Monster_Trick, trick);
            textObj->setAsciiString(text);
        }
        sprintf(name, "hlsec%da", i + 1);
        textObj = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0) {
            if (done) {
                gGenMonsterTrickReqName(trickBuf.str, cFEStateCareerStats::highlightTrickTypeTable[idx], 100);
                textObj->setAsciiString(trickBuf.str);
            } else {
                textObj->setUnicodeStringByID(GetHashValue32("kT_FEUnlockMonsterTrick"));
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setupRacePlatinumMedalsList__19cFEStateCareerStats);
#ifdef SKIP_ASM
struct cUIText;
extern char str_pct_s_Race[];


/**
 * Fills the career-stats race platinum medal list: five rows from the scroll position (+0x50).
 *
 * Shows "race_arrowup" while the scroll is above 0 and "race_arrowdown" while rows remain below; "race_medals" reads
 * "%d / %d" (owned +0x5C of the total +0x58). Each row gets its peak number (cFEStateCareerStats::racePeakTable + 1),
 * the location name (cBENewRaceInterface::getLocationName of cFEStateCareerStats::raceLocationTable; "%s Race" with the
 * mode-4 time for every third event, else the mode-0 time), the best time formatted by formatMinutesSeconds
 * (cBENewRaceInterface_getPlatinumGoal) and the "race_medal%d" icon when bit idx of
 * +0x60 is set; rows past the total are hidden.
 *
 */
void cFEStateCareerStats::setupRacePlatinumMedalsList()
{
    cFEStateCareerStats* self = this;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    if (self->mTopRaceEvent > 0) {
        self->showObjSafe("race_arrowup");
    } else {
        self->hideObjSafe("race_arrowup");
    }
    if (self->mTopRaceEvent + 5 < self->mTotalRaceEvent) {
        self->showObjSafe("race_arrowdown");
    } else {
        self->hideObjSafe("race_arrowdown");
    }
    char buf[32];
    cUIText* textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32("race_medals"));
    sprintf(buf, "%d / %d", self->mTotalOwnedRaceEvent, self->mTotalRaceEvent);
    textWidget->setAsciiString(buf);
    for (int i = 0; i < 5; i++) {
        int idx = i + self->mTopRaceEvent;
        if (idx < self->mTotalRaceEvent) {
            char peak[32];
            char num[16];
            char track[32];
            char text[32];
            char medal[80];
            sprintf(peak, "race_peakNum%d", i);
            textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(peak));
            sprintf(num, "%d", cFEStateCareerStats::racePeakTable[idx] + 1);
            textWidget->setAsciiString(num);
            sprintf(track, "race_track%d", i);
            textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(track));
            int raceTime;
            if (idx % 3 == 0) {
                sprintf(text, str_pct_s_Race,
                        (char*)race->getLocationName(cFEStateCareerStats::raceLocationTable[idx]));
                raceTime = race->getPlatinumGoal(cFEStateCareerStats::raceLocationTable[idx], 4);
                textWidget->setAsciiString(text);
            } else {
                raceTime = race->getPlatinumGoal(cFEStateCareerStats::raceLocationTable[idx], 0);
                textWidget->setAsciiString((char*)race->getLocationName(cFEStateCareerStats::raceLocationTable[idx]));
            }
            sprintf(text, "time%d", i);
            textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(text));
            textWidget->setAsciiString(formatMinutesSeconds(raceTime));
            sprintf(medal, "race_medal%d", i);
            if (self->mbitOwnedRaceMedal & (1 << idx)) {
                self->showObjSafe(medal);
            } else {
                self->hideObjSafe(medal);
            }
        } else {
            char peak[32];
            char track[32];
            char time[32];
            char medal[32];
            sprintf(peak, "race_peakNum%d", i);
            self->hideObjSafe(peak);
            sprintf(track, "race_track%d", i);
            self->hideObjSafe(track);
            sprintf(time, "time%d", i);
            self->hideObjSafe(time);
            sprintf(medal, "race_medal%d", i);
            self->hideObjSafe(medal);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setupFSPlatinumMedalsList__19cFEStateCareerStats);
#ifdef SKIP_ASM
struct cUIText;
extern char str_pct_s_Jam[];


/**
 * Fills the career-stats freestyle platinum medal list: five rows from the scroll position (+0x54).
 *
 * Like the race list with the "fs_" widgets: the peak number is idx / 4 + 1, the location name of
 * cFEStateCareerStats::freestyleLocationTable ("%s Jam" with the mode-5 score for every fourth event, else the score
 * of the location's mode from cBENewRaceInterface::getLocationDefaultGameEvent), the points
 * as "%d" and the medal icon by bit idx of +0x70; the counter reads +0x6C of +0x68.
 *
 */
void cFEStateCareerStats::setupFSPlatinumMedalsList()
{
    cFEStateCareerStats* self = this;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    if (self->mTopFreestyleEvent > 0) {
        self->showObjSafe("fs_arrowup");
    } else {
        self->hideObjSafe("fs_arrowup");
    }
    if (self->mTopFreestyleEvent + 5 < self->mTotalFreestyleEvent) {
        self->showObjSafe("fs_arrowdown");
    } else {
        self->hideObjSafe("fs_arrowdown");
    }
    char buf[32];
    cUIText* hdr = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32("fs_medals"));
    sprintf(buf, "%d / %d", self->mTotalOwnedFSEvent, self->mTotalFreestyleEvent);
    hdr->setAsciiString(buf);
    cUIText* textWidget;
    for (int i = 0; i < 5; i++) {
        int idx = i + self->mTopFreestyleEvent;
        if (idx < self->mTotalFreestyleEvent) {
            char peak[32];
            char num[16];
            char track[32];
            char text[16];
            char timeName[32];
            char medal[64];
            int level = idx / 4;
            sprintf(peak, "fs_peakNum%d", i);
            textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(peak));
            sprintf(num, "%d", level + 1);
            textWidget->setAsciiString(num);
            sprintf(track, "fs_track%d", i);
            textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(track));
            int eventPoints;
            if (idx % 4 == 0) {
                sprintf(text, str_pct_s_Jam,
                        (char*)race->getLocationName(cFEStateCareerStats::freestyleLocationTable[idx]));
                textWidget->setAsciiString(text);
                eventPoints = race->getPlatinumGoal(cFEStateCareerStats::freestyleLocationTable[idx], 5);
            } else {
                textWidget->setAsciiString(
                        (char*)race->getLocationName(cFEStateCareerStats::freestyleLocationTable[idx]));
                eventPoints = race->getPlatinumGoal(cFEStateCareerStats::freestyleLocationTable[idx],
                                                    race->getLocationDefaultGameEvent(
                        cFEStateCareerStats::freestyleLocationTable[idx]));
            }
            sprintf(text, "%d", eventPoints);
            sprintf(timeName, "fs_points%d", i);
            textWidget = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(timeName));
            textWidget->setAsciiString(text);
            sprintf(medal, "fs_medal%d", i);
            if (self->mbitOwnedFSMedal & (1 << idx)) {
                self->showObjSafe(medal);
            } else {
                self->hideObjSafe(medal);
            }
        } else {
            char peak[32];
            char track[32];
            char time[32];
            char medal[32];
            sprintf(peak, "fs_peakNum%d", i);
            self->hideObjSafe(peak);
            sprintf(track, "fs_track%d", i);
            self->hideObjSafe(track);
            sprintf(time, "fs_points%d", i);
            self->hideObjSafe(time);
            sprintf(medal, "fs_medal%d", i);
            self->hideObjSafe(medal);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setTextSafe__19cFEStateCareerStatsPcPCc);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Sets the text of the screen object named @p name when it exists.
 *
 * @param name  the object's name
 * @param str   the ASCII text
 */
void cFEStateCareerStats::setTextSafe(char* name, const char* str)
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
    if (text != 0) {
        text->setAsciiString(str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", setupRidersBest__19cFEStateCareerStats);
#ifdef SKIP_ASM
struct cUIText;
extern char str_pct_d_sec[];

// One "best" record per stat: the value and the track it was set on.
struct sBestEntry_6890 {
    int value;
    int track;
};




/**
 * Fills the rider's-best page with the best records of user 0's character and the location of each.
 *
 * The record block comes from cBEScoreInterface::getPlayerBestStats() on the score interface (8), profile 0. Knockouts, ubers, super
 * ubers and uber grinds show as "%d", handplants and airtime as "%d sec.", the longest rail as "%0.1f m."
 * (value / 100), each with "[location]" from the race interface; a record of 0 or less shows "-" and "- - -".
 * "favoriteEvent" shows the best combo (record 4) under the label kT_ovrcmnBestCombo, whose text widget is
 * not null-checked. Texts are set through cFEStateCareerStats::setTextSafe() (On Tour setTextSafe).
 *
 */
void cFEStateCareerStats::setupRidersBest()
{
    cFEStateCareerStats* self = this;
    char buf[112];
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBEScoreInterface* iface8 = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    tRiderBest best = *(tRiderBest*)iface8->getPlayerBestStats(0, cBELibrary_getCharacterID(0));
    int value;
    int track;

    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[0].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[0].track;
        if (value > 0) {
            sprintf(buf, "%d", value);
            self->setTextSafe("ko", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("ko_event", buf);
        } else {
            self->setTextSafe("ko", "-");
            self->setTextSafe("ko_event", "- - -");
        }
    }
    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[5].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[5].track;
        if (value > 0) {
            sprintf(buf, str_pct_d_sec, value);
            self->setTextSafe("handplants", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("handplants_event", buf);
        } else {
            self->setTextSafe("handplants", "-");
            self->setTextSafe("handplants_event", "- - -");
        }
    }
    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[1].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[1].track;
        if (value > 0) {
            sprintf(buf, "%d", value);
            self->setTextSafe("ubers", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("ubers_event", buf);
        } else {
            self->setTextSafe("ubers", "-");
            self->setTextSafe("ubers_event", "- - -");
        }
    }
    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[2].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[2].track;
        if (value > 0) {
            sprintf(buf, "%d", value);
            self->setTextSafe("superubers", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("superubers_event", buf);
        } else {
            self->setTextSafe("superubers", "-");
            self->setTextSafe("superubers_event", "- - -");
        }
    }
    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[3].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[3].track;
        if (value > 0) {
            sprintf(buf, "%d", value);
            self->setTextSafe("ubergrinds", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("ubergrinds_event", buf);
        } else {
            self->setTextSafe("ubergrinds", "-");
            self->setTextSafe("ubergrinds_event", "- - -");
        }
    }
    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[6].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[6].track;
        if (value > 0) {
            sprintf(buf, "%0.1f m.", fptodp((float)value * 0.01f));
            self->setTextSafe("longrail", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("longrail_event", buf);
        } else {
            self->setTextSafe("longrail", "-");
            self->setTextSafe("longrail_event", "- - -");
        }
    }
    {
        value = ((sBestEntry_6890*)&best.eventStat[0][0])[7].value;
        track = ((sBestEntry_6890*)&best.eventStat[0][0])[7].track;
        if (value > 0) {
            sprintf(buf, str_pct_d_sec, value);
            self->setTextSafe("airtime", buf);
            sprintf(buf, "[%s]", (char*)race->getLocationName(track));
            self->setTextSafe("airtime_event", buf);
        } else {
            self->setTextSafe("airtime", "-");
            self->setTextSafe("airtime_event", "- - -");
        }
    }
    cUIText* title = (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32("favoriteEvent_label"));
    title->setUnicodeStringByID(GetHashValue32("kT_ovrcmnBestCombo"));
    if (((sBestEntry_6890*)&best.eventStat[0][0])[4].value > 0) {
        sprintf(buf, "%d", ((sBestEntry_6890*)&best.eventStat[0][0])[4].value);
    } else {
        // strcpy(buf, "-"): gcc's inline strcpy of a literal is a 2-byte aligned copy
        __builtin_memcpy(buf, "-", 2);
    }
    self->setTextSafe("favoriteEvent", buf);
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", getOwnedMedalByith__19cFEStateCareerStatsUiii);
#ifdef SKIP_ASM
/**
 * Returns the bit number of the @p n-th set bit (counting from 0) among the low @p count bits of @p mask.
 *
 * @param mask   the bit set
 * @param n      which set bit
 * @param count  how many bits to look at
 * @return the bit number, or -1 when there are not that many
 */
int cFEStateCareerStats::getOwnedMedalByith(unsigned int mask, int n, int count)
{
    int seen = -1;
    for (int i = 0; i < count; i++) {
        unsigned int bit = 1u << i;
        if (mask & bit) {
            seen++;
            if (seen == n) return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatecareerstats", initTotalEventMedal__19cFEStateCareerStats);
#ifdef SKIP_ASM
int cBENewPlayerInterface_getRiderCharID(void* self, int idx) __asm__("getRiderCharID__C21cBENewPlayerInterfacei");
int cBERewardInterface_getTrackMedal(void* self, int a, int charID, int mode, int track)
    __asm__("getTrackMedal__C18cBERewardInterfaceiiii");

/**
 * Counts the career-stats events and the platinum medals the human rider owns.
 *
 * For each peak not locked for the human rider (cBERewardInterface::isPeakLocked returns 0; peaks 1 and 2 can be) adds 3, 3 or 2 race
 * events (+0x58) and 4 freestyle events (+0x68). Then for the 8 race events (cFEStateCareerStats::raceLocationTable;
 * mode 4 for every third, else 0) and the 12 freestyle events (cFEStateCareerStats::freestyleLocationTable; mode 5 for
 * every fourth, else cBENewRaceInterface::getLocationDefaultGameEvent's mode) whose
 * cBERewardInterface::getTrackMedal is 0, sets bit i of +0x60 / +0x70 and counts +0x5C / +0x6C. All events are checked
 * whether or not their peak is counted.
 *
 */
void cFEStateCareerStats::initTotalEventMedal()
{
    cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBENewRaceInterface* game = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    char charID = cBENewPlayerInterface_getRiderCharID(player, player->getHumanRider(false));
    if (reward->isPeakLocked(player->getHumanRider(false), 0) == 0) {
        mTotalRaceEvent += 3;
        mTotalFreestyleEvent += 4;
    }
    if (reward->isPeakLocked(player->getHumanRider(false), 1) == 0) {
        mTotalRaceEvent += 3;
        mTotalFreestyleEvent += 4;
    }
    if (reward->isPeakLocked(player->getHumanRider(false), 2) == 0) {
        mTotalRaceEvent += 2;
        mTotalFreestyleEvent += 4;
    }
    for (int i = 0; i < 8; i++) {
        int mode = 0;
        if (i % 3 == 0) mode = 4;
        char medal = cBERewardInterface_getTrackMedal(reward, 0, charID, mode,
                                                      cFEStateCareerStats::raceLocationTable[i]);
        if (medal == 0) {
            mbitOwnedRaceMedal |= 1 << i;
            mTotalOwnedRaceEvent += 1;
        }
    }
    for (int i = 0; i < 12; i++) {
        int mode;
        if ((i & 3) == 0) {
            mode = 5;
        } else {
            mode = game->getLocationDefaultGameEvent(cFEStateCareerStats::freestyleLocationTable[i]);
        }
        char medal = cBERewardInterface_getTrackMedal(reward, 0, charID, mode,
                                                      cFEStateCareerStats::freestyleLocationTable[i]);
        if (medal == 0) {
            mbitOwnedFSMedal |= 1 << i;
            mTotalOwnedFSEvent += 1;
        }
    }
}
#endif
