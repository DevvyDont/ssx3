#include "common.h"
#include "libc.h"
#include "be/be.h"
#include "be/begamemode.h"
#include "be/beinterface.h"
#include "be/beintnewrace.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/lobbyapi.h"
#include "fe/festatenethelppopup.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatestats.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/onlineevent.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"

//100%
INCLUDE_ASM("fe/festatestats", __13cFEStateStatsP9cUIEngine);
#ifdef SKIP_ASM
cFEStateStats::cFEStateStats(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mbShowTime = true;
    setHashName(kStateID);
    miMode = kMODE_OVERALL;
    miFocusMenu = kMENU_HEADINGS;
    miFirstResult = 0;
    for (int menu = 0; menu < kMENU_NUM; menu++) {
        mpMenus[menu] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", __13cFEStateStats);
#ifdef SKIP_ASM
cFEStateStats::cFEStateStats() : cFEStateNet(0, 0)
{
    miMode = kMODE_OVERALL;
    miFocusMenu = kMENU_HEADINGS;
    miFirstResult = 0;
    for (int menu = 0; menu < kMENU_NUM; menu++) {
        mpMenus[menu] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onCreateScreen__13cFEStateStats);
#ifdef SKIP_ASM
void cFEStateStats::onCreateScreen()
{
    mpScreen = mpEngine->addScreen(this, "249Stats");
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
        fillResultRows();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", publishPresence__13cFEStateStats);
#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);

/** Tells the player's buddies that they are looking at the rankings. */
void cFEStateStats::publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (!BuddyMan_isLoggedIn(BuddyMan_mBuddyMan)) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    BuddyMan_mBuddyMan->setPresence(1, 5, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onUpdate__13cFEStateStats);
#ifdef SKIP_ASM
void cFEStateStats::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onWidgetCreate__13cFEStateStatsP8cUIThing);
#ifdef SKIP_ASM
/** Keeps the four menus and shows each widget as the screen starts with it. */
void cFEStateStats::onWidgetCreate(cUIThing* pWidget)
{
    if (pWidget->isNamed("EventList") || pWidget->isNamed("CourseList")) {
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        pWidget->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    } else if (pWidget->isNamed("EventLeftArrow")) {
        pWidget->setVisible(false);
    } else if (pWidget->isNamed("rankhl")) {
        pWidget->setVisible(true);
    } else if (pWidget->isNamed("EventRightArrow")) {
        pWidget->setVisible(false);
    } else if (pWidget->isNamed("CourseLeftArrow")) {
        pWidget->setVisible(false);
    } else if (pWidget->isNamed("CourseRightArrow")) {
        pWidget->setVisible(false);
    } else if (pWidget->isNamed("sliderbox")) {
        pWidget->setVisible(true);
    } else if (pWidget->isNamed("slider")) {
        pWidget->setVisible(true);
    } else if (pWidget->isNamed("Txt_Overal")) {
        pWidget->setFocus(true);
    } else if (pWidget->isNamed("Txt_Race")) {
        pWidget->setFocus(true);
    } else if (pWidget->isNamed("Txt_FreeStyle")) {
        pWidget->setFocus(true);
    } else if (pWidget->isNamed("Title")) {
        pWidget->setVisible(true);
    } else if (pWidget->isNamed("HeadingsMenu")) {
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        pWidget->setFocus(true);
        mpMenus[kMENU_HEADINGS] = (cUIMenu*)pWidget;
    } else if (pWidget->isNamed("EventsMenu")) {
        mpMenus[kMENU_EVENTS] = (cUIMenu*)pWidget;
        ((cUIMenu*)pWidget)->setDisableDirSound(true);
    } else if (pWidget->isNamed("CoursesMenu")) {
        mpMenus[kMENU_COURSES] = (cUIMenu*)pWidget;
        ((cUIMenu*)pWidget)->setDisableDirSound(true);
    } else if (pWidget->isNamed("ResultsMenu")) {
        ((cUIMenu*)pWidget)->setScrollableMenu(kNumResultRows);
        mpMenus[kMENU_RESULTS] = (cUIMenu*)pWidget;
        ((cUIMenu*)pWidget)->setInputMap(1);
        mpMenus[kMENU_RESULTS]->setFocus(true);
    } else {
        char name[32];
        for (int row = 0; row < kNumResultRows; row++) {
            sprintf(name, "resultsItem0%d", row);
            if (pWidget->isNamed(name)) {
                pWidget->setVisible(true);
                break;
            }
            sprintf(name, "pointsItem0%d", row);
            if (pWidget->isNamed(name)) {
                pWidget->setVisible(true);
                break;
            }
            sprintf(name, "personaItem0%d", row);
            if (pWidget->isNamed(name)) {
                pWidget->setVisible(true);
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onGainTransition__13cFEStateStatsb);
#ifdef SKIP_ASM
bool cFEStateStats::onGainTransition(bool bFirstTime)
{
    publishPresence();
    if (bFirstTime) {
        setMode(kMODE_OVERALL);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillResultRows__13cFEStateStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Writes the ten visible results from the lobby's rank list; a row past its end is blank.
 *
 * (Likely a bug: only the filled rows ask whether their widgets exist.)
 */
void cFEStateStats::fillResultRows()
{
    extern char str_sp __asm__("str_sp");
    char name[32];
    char text[64];
    int score;
    int unused;                 // the row's second score
    if (mpScreen != 0) {
        int numResults = LobbyMan_mLobbyMan->getNumRankRows();
        cUIMenu* menu = (cUIMenu*)getWidget("ResultsMenu");
        if (menu != 0) {
            if (menu->getScrollNum() != numResults) {
                menu->setScrollableMenu(numResults);
                if (numResults == 0) {
                    menu->setScrollableMenu(1);
                }
            }
        }
        int result = miFirstResult;
        if (numResults > kNumResultRows && numResults - result < kNumResultRows) {
            result = numResults - kNumResultRows;
        }
        int row;
        int* pUnused;
        int* pScore;
        pScore = &score;
        pUnused = &unused;
        for (row = 0; row < kNumResultRows; row++, result++) {
            sprintf(name, "personaItem0%i", row);
            cUIText* personaText = (cUIText*)getWidget(name);
            sprintf(name, "resultsItem0%i", row);
            cUIText* rankText = (cUIText*)getWidget(name);
            sprintf(name, "pointsItem0%i", row);
            cUIText* scoreText = (cUIText*)getWidget(name);
            LobbyApiRankT* rankRow = (LobbyApiRankT*)LobbyMan_mLobbyMan->getRankRow(result, pScore, pUnused);
            if (rankRow != 0 && numResults > 0) {
                if (scoreText != 0) {
                    if (mbShowTime) {
                        formatTime(text, score);
                    } else {
                        sprintf(text, "%d", score);
                    }
                    scoreText->setAsciiString(text);
                }
                if (personaText != 0) {
                    personaText->setAsciiString(rankRow->strName);
                }
                if (rankText != 0) {
                    sprintf(text, "% 3d:", rankRow->iRank);
                    rankText->setAsciiString(text);
                }
            } else {
                rankText->setAsciiString(&str_sp);
                scoreText->setAsciiString(&str_sp);
                personaText->setAsciiString(&str_sp);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillHelpPopup__13cFEStateStatsP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
void cFEStateStats::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP249HighScore");
    popup->setDescription(0, GetHashValue32("kT_HELP249HighScoreMessages"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_BTNEAMessenger"), 2);
    popup->setOption(3, GetHashValue32("kT_HELP249ScrollScore"), 8);
    popup->setOption(4, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onWidgetEvent__13cFEStateStatsP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * A heading highlighted switches to its mode, a list turned asks for other results, and the highlight follows the
 * focused widget. kONPREV goes back to the online menu, kONMISC opens the messenger.
 */
void cFEStateStats::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    cUIThing* widget;
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case kONPREV:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        return;
    case kONCHANGE:
        if (pWidget->isNamed("EventList")) {
            fillCourseList();
        } else if (pWidget->isNamed("CourseList")) {
            requestResults(((cUIListBox*)pWidget)->getCurrentEntryData());
            fillResultRows();
        }
        // (and the list is the one in focus)
    case kONGAINFOCUS:
        if (mpScreen == 0) {
            return;
        }
        if (pWidget->isNamed("Txt_Overal")) {
            setMode(kMODE_OVERALL);
        } else if (pWidget->isNamed("Txt_FreeStyle")) {
            setMode(kMODE_FREESTYLE);
        } else if (pWidget->isNamed("Txt_Race")) {
            setMode(kMODE_RACE);
        } else if (pWidget->isNamed("EventList")) {
            pWidget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
            widget = getWidget("EventRightArrow");
            widget->setVisible(true);
            widget = getWidget("EventLeftArrow");
            widget->setVisible(true);
            widget = getWidget("event_hl");
            widget->setVisible(true);
        } else if (pWidget->isNamed("CourseList")) {
            pWidget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
            widget = getWidget("CourseRightArrow");
            widget->setVisible(true);
            widget = getWidget("CourseLeftArrow");
            widget->setVisible(true);
            widget = getWidget("course_hl");
            widget->setVisible(true);
        } else {
            char name[32];
            for (int row = 0; row < kNumResultRows; row++) {
                sprintf(name, "resultsItem0%d", row);
                if (pWidget->isNamed(name)) {
                    t3Vector position;
                    t3Vector size;
                    cUIThing* rankHighlight = getWidget("rankhl");
                    pWidget->getAbsPosition(&position);
                    pWidget->getSize(&size);
                    position.y = position.y - size.y + 14.0f;
                    position.x = position.x + -40.0f;
                    rankHighlight->mPosition = position;
                    rankHighlight->setVisible(true);
                    placeScrollSlider(row + miFirstResult, LobbyMan_mLobbyMan->getNumRankRows());
                    break;
                }
            }
        }
        break;
    case kONLOSEFOCUS:
        if (pWidget->isNamed("Txt_Overal")) {
            if (miMode != kMODE_OVERALL) {
                break;
            }
            pWidget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (pWidget->isNamed("Txt_FreeStyle")) {
            if (miMode != kMODE_FREESTYLE) {
                break;
            }
            pWidget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (pWidget->isNamed("Txt_Race")) {
            if (miMode != kMODE_RACE) {
                break;
            }
            pWidget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (pWidget->isNamed("EventList")) {
            pWidget->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
            widget = getWidget("EventRightArrow");
            widget->setVisible(false);
            widget = getWidget("EventLeftArrow");
            widget->setVisible(false);
            widget = getWidget("event_hl");
            widget->setVisible(false);
            goto done;
        } else if (pWidget->isNamed("CourseList")) {
            pWidget->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
            widget = getWidget("CourseRightArrow");
            widget->setVisible(false);
            widget = getWidget("CourseLeftArrow");
            widget->setVisible(false);
            widget = getWidget("course_hl");
            widget->setVisible(false);
        }
        cFEStateNet::onWidgetEvent(pWidget, Event);
        return;
    case kONMISC:
        if ((mAttrState & 6) == 0) {        // (no popup is open)
            openMessenger();
        }
        return;
    case kONNEXT:
        return;
    default:
        goto other;
    }
    cFEStateNet::onWidgetEvent(pWidget, Event);
    return;
done:       // (one call for all would do; retail's code has them apart)
    cFEStateNet::onWidgetEvent(pWidget, Event);
    return;
other:
    cFEStateNet::onWidgetEvent(pWidget, Event);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", placeScrollSlider__13cFEStateStatsii);
#ifdef SKIP_ASM
/** Puts the slider beside result @p result of @p count, and shows it on its track. */
void cFEStateStats::placeScrollSlider(int result, int count)
{
    if (mpScreen == 0) return;
    if (result < 0) return;
    if (count < result) return;
    if (count <= 0) return;
    cUIThing* track = getWidget("sliderbox");
    cUIThing* slider = getWidget("slider");
    if (slider == 0) return;
    if (track == 0) return;
    t3Vector trackSize;
    track->getSize(&trackSize);
    t3Vector trackPosition = track->mPosition;
    float place = (float)result;
    if (count >= 2) count--;
    float step = (trackSize.y + -17.0f) / (float)count;
    t3Vector position = slider->mPosition;
    position.y = trackPosition.y + place * step + 20.0f;
    slider->mPosition = position;
    slider->setVisible(true);
    track->setVisible(true);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", setMode__13cFEStateStatsi);
#ifdef SKIP_ASM
static inline void show(cUIThing* widget, bool visible)
{
    if (widget != 0) {
        widget->setVisible(visible);
    }
}

static inline void whiten(cUIThing* widget)
{
    if (widget != 0) {
        widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

/** Turns the screen to @p mode: its heading, its lists and their results. */
void cFEStateStats::setMode(int mode)
{
    bool32 changed = miMode != mode;
    miMode = mode;
    if (mpScreen == 0) {
        return;
    }
    cUIThing* widget;
    switch (mode) {
    case kMODE_FREESTYLE:
        mbShowTime = false;
        showEventPickers(true);
        widget = getWidget("Txt_FreeStyle");
        whiten(widget);
        widget = getWidget("Txt_Overal");
        whiten(widget);
        widget = getWidget("Txt_Race");
        whiten(widget);
        widget = getWidget("Overal_hl");
        show(widget, false);
        widget = getWidget("Race_hl");
        show(widget, false);
        widget = getWidget("Freestyle_hl");
        show(widget, true);
        {
            cUIText* text = (cUIText*)getWidget("Txt_TimePoints");
            if (text != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPoints"));
            }
        }
        if (changed) {
            fillEventList();
        }
        break;
    case kMODE_OVERALL:
        mbShowTime = false;
        showEventPickers(false);
        widget = getWidget("Txt_Overal");
        whiten(widget);
        widget = getWidget("Txt_FreeStyle");
        whiten(widget);
        widget = getWidget("Txt_Race");
        whiten(widget);
        widget = getWidget("Overal_hl");
        show(widget, true);
        widget = getWidget("Race_hl");
        show(widget, false);
        widget = getWidget("Freestyle_hl");
        show(widget, false);
        {
            cUIText* text = (cUIText*)getWidget("Txt_TimePoints");
            if (text != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPoints"));
            }
        }
        requestResults(0);
        break;
    case kMODE_RACE:
        mbShowTime = true;
        showEventPickers(true);
        widget = getWidget("Txt_Race");
        whiten(widget);
        widget = getWidget("Txt_Overal");
        whiten(widget);
        widget = getWidget("Txt_FreeStyle");
        whiten(widget);
        widget = getWidget("Overal_hl");
        show(widget, false);
        widget = getWidget("Race_hl");
        show(widget, true);
        widget = getWidget("Freestyle_hl");
        show(widget, false);
        {
            cUIText* text = (cUIText*)getWidget("Txt_TimePoints");
            if (text != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTime"));
            }
        }
        if (changed) {
            fillEventList();
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", showEventPickers__13cFEStateStatsi);
#ifdef SKIP_ASM
/** Shows or hides the event and the course list with their titles and boxes. */
void cFEStateStats::showEventPickers(int visible)
{
    if (mpScreen == 0) {
        return;
    }
    showWidget("Txt_event", visible);
    showWidget("EventsMenu", visible);
    showWidget("EventList", visible);
    showWidget("txt_Course", visible);
    showWidget("CoursesMenu", visible);
    showWidget("CourseList", visible);
    showWidget("coursebox", visible);
    showWidget("eventbox", visible);
    if (!visible) {
        showWidget("event_hl", false);
        showWidget("course_hl", false);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillEventList__13cFEStateStats);
#ifdef SKIP_ASM
/** Lists the mode's events, then their courses. The free rides go by the back country's name here. */
void cFEStateStats::fillEventList()
{
    cUIListBox* events = (cUIListBox*)getWidget("EventList");
    if (events == 0) {
        return;
    }
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    switch (miMode) {
    case kMODE_OVERALL:
        events->deleteAllEntries();
        events->setStatic(true);
        break;
    case kMODE_RACE:
        events->deleteAllEntries();
        events->setStatic(false);
        for (int i = 0; i < 2; i++) {
            int gameMode = raceEventIds[i];
            if (gameMode == kGAMEMODE_FREERIDE) {
                events->addEntryByStringID(GetHashValue32("kT_CMNBackCountry"), (void*)kGAMEMODE_FREERIDE);
            } else {
                events->addEntryByAsciiString((const char*)newRace->getModeName1(gameMode), gameMode);
            }
        }
        fillCourseList();
        break;
    case kMODE_FREESTYLE:
        events->deleteAllEntries();
        events->setStatic(false);
        for (int i = 0; i < 4; i++) {
            int gameMode = freestyleEventIds[i];
            if (gameMode == kGAMEMODE_FREERIDE) {
                events->addEntryByStringID(GetHashValue32("kT_CMNBackCountry"), (void*)kGAMEMODE_FREERIDE);
            } else {
                events->addEntryByAsciiString((const char*)newRace->getModeName1(gameMode), gameMode);
            }
        }
        fillCourseList();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillCourseList__13cFEStateStats);
#ifdef SKIP_ASM
/**
 * Lists the courses of the event picked and asks for the first one's results.
 *
 * (Likely a bug: when no course has the event, `first` is read without a value.)
 */
void cFEStateStats::fillCourseList()
{
    cUIListBox* list = (cUIListBox*)getWidget("EventList");
    if (list == 0) {
        return;
    }
    int gameMode = list->getCurrentEntryData();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    list = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("CourseList"));
    if (list == 0) {
        return;
    }
    list->deleteAllEntries();
    bool32 found = false;
    tStatsCourse first;
    int i;
    for (i = 0; i < kNumCourses; i++) {
        tStatsCourse course = cFEStateStats_courseTable[i];
        if (course.iGameMode == gameMode && course.iMode == miMode) {
            list->addEntryByAsciiString(newRace->getLocationName(course.iLocation), course.iRankList);
            if (!found) {
                first = course;
                found = true;
            }
        }
    }
    if (first.iRankList >= 0) {
        if (first.iRankList < kNumCourses) {
            requestResults(first.iRankList);
            list->setCurrentEntryByIndex(0);
            ((cUIMenu*)getWidget("ResultsMenu"))->setSelectedByIndex(0);
        }
    }
    fillResultRows();
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", requestResults__13cFEStateStatsi);
#ifdef SKIP_ASM
/** Asks the lobby server for rank list @p rankList; kNetEvent_RankListUpdate says when it is here. */
void cFEStateStats::requestResults(int rankList)
{
    miFirstResult = 0;
    LobbyMan_mLobbyMan->selectRankList(rankList);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onWidgetMenu__13cFEStateStatsP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateStats::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kSCROLLUPDATE:
        miFirstResult = index;
        fillResultRows();
        break;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onInputAlways__13cFEStateStatsP8cUIInput);
#ifdef SKIP_ASM
/** Up and down go from menu to menu; left and right are the lists' own. */
void cFEStateStats::onInputAlways(cUIInput* pInput)
{
    cUIState::onInputAlways(pInput);
    if ((pInput->isUp() || pInput->isDown() || pInput->isRight() || pInput->isLeft()) && miFocusMenu < kMENU_RESULTS) {
        if (pInput->isUp()) {
            focusPrevMenu();
        } else if (pInput->isDown()) {
            focusNextMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onNetEvent__13cFEStateStatsiPv);
#ifdef SKIP_ASM
/** Shows the results that arrived; every other event is cFEStateNet's. */
int cFEStateStats::onNetEvent(int msg, void* data)
{
    if (msg == kNetEvent_RankListUpdate) {
        fillResultRows();
        mpMenus[kMENU_RESULTS]->setSelectedByIndex(0);
        return 0;
    }
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", focusNextMenu__13cFEStateStats);
#ifdef SKIP_ASM
/** Moves the focus down to the next visible menu. The results keep theirs, so the walk goes past them. */
void cFEStateStats::focusNextMenu()
{
    cUISoundInterface* sound = mpEngine->mpSound;
    if (sound == 0) sound = &gUISoundNull;
    if (sound != 0) {
        sound->playSound(1);
    }
    if (miFocusMenu != kMENU_RESULTS) {
        mpMenus[miFocusMenu]->setFocus(false);
    }
    miFocusMenu += 1;
    if (miFocusMenu >= kMENU_NUM) {
        miFocusMenu = kMENU_HEADINGS;
    }
    if (miFocusMenu == kMENU_RESULTS) {
        mpMenus[kMENU_RESULTS]->setFocus(true);
        focusNextMenu();
    } else {
        cUIMenu* menu = mpMenus[miFocusMenu];
        if (menu->mAttr.isVisible()) {
            menu->setFocus(true);
        } else {
            focusNextMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", focusPrevMenu__13cFEStateStats);
#ifdef SKIP_ASM
/** Moves the focus up to the previous visible menu, as focusNextMenu does down. */
void cFEStateStats::focusPrevMenu()
{
    cUISoundInterface* sound = mpEngine->mpSound;
    if (sound == 0) sound = &gUISoundNull;
    if (sound != 0) {
        sound->playSound(1);
    }
    if (miFocusMenu != kMENU_RESULTS) {
        mpMenus[miFocusMenu]->setFocus(false);
    }
    miFocusMenu -= 1;
    if (miFocusMenu >= kMENU_NUM) {     // (unsigned: below the first)
        miFocusMenu = kMENU_RESULTS;
    }
    if (miFocusMenu == kMENU_RESULTS) {
        mpMenus[kMENU_RESULTS]->setFocus(true);
        focusPrevMenu();
    } else {
        cUIMenu* menu = mpMenus[miFocusMenu];
        if (menu->mAttr.isVisible()) {
            menu->setFocus(true);
        } else {
            focusPrevMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", formatTime__13cFEStateStatsPci);
#ifdef SKIP_ASM
/** Writes @p frames, 60 to the second, as [hours:]minutes:seconds.milliseconds. */
void cFEStateStats::formatTime(char* text, int frames)
{
    float time = frames * (1.0f / 60.0f);
    int milliseconds = (int)((time - (int)time) * 1000.0f);
    int seconds = (int)time;
    int minutes = seconds / 60;
    int hours = minutes / 60;
    seconds -= minutes * 60;
    minutes -= hours * 60;
    if (hours > 0) {
        sprintf(text, "%02d:%02d:%02d.%02d", hours, minutes, seconds, milliseconds);
    } else {
        sprintf(text, "%02d:%02d.%02d", minutes, seconds, milliseconds);
    }
}
#endif
