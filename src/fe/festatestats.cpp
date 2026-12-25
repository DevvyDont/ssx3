#include "vtable.h"
#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uiscrollbar.h"
#include "bx/appman.h"
#include "util/menu.h"
#include "ui/uithing.h"
#include "fe/festatenethelppopup.h"
#include "ui/uimenu.h"
#include "fe/screenpopup.h"
#include "fe/keyboardpopup.h"
#include "be/beintnewrace.h"
#include "ui/uitext.h"
#include "fe/festatelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festateonlineagreement.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatechatroom.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" int addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int a2);
extern "C" void setCurrentEntryByIndex__10cUIListBoxi(void* self, int a1);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern "C" int getCurrentEntryData__C10cUIListBox(void* a);
extern "C" void deleteAllEntries__10cUIListBox(void* self);
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/festatestats", __13cFEStateStatsP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg


/**
 * Constructs the online stats screen state ("249Stats"): overall mode, first result 0, no menus bound yet.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet, no parent), stores cFEStateStats_vtbl, mbShowTime 1 and
 * mHashName 0x42, and zeroes miMode, miFocusMenu, miFirstResult and mpMenus[4].
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 */
cFEStateStats::cFEStateStats(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mbShowTime = 1;
    mHashName = 66;
    cFEStateStats* feStateStats = this;
    feStateStats->miMode = 0;
    feStateStats->miFocusMenu = 0;
    feStateStats->miFirstResult = 0;
    for (int i = 3; i >= 0; i--) {
        feStateStats->mpMenus[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", __13cFEStateStats);
#ifdef SKIP_ASM
/**
 * Constructs the online stats state without an engine or owner: cFEStateNet::cFEStateNet(0, 0), then clears
 * miMode, miFocusMenu and miFirstResult and the four words at +0x6D0, and installs cFEStateStats_vtbl.
 */
cFEStateStats::cFEStateStats() : cFEStateNet(0, 0)
{
    miMode = 0;
    miFocusMenu = (unsigned int)0;
    miFirstResult = 0;
    for (int i = 0; i < 4; i++)
        mpMenus[i] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onCreateScreen__13cFEStateStats);
#ifdef SKIP_ASM
extern "C" void fillResultRows__13cFEStateStats(cFEStateStats* self);

/**
 * Opens the "249Stats" screen and, once it exists, fills the result rows (cFEStateStats::fillResultRows).
 */
void cFEStateStats::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("249Stats"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        this->fillResultRows();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", publishPresence__13cFEStateStats);
#ifdef SKIP_ASM
/**
 * Makes sure BuddyMan exists and is started, then sets the player's buddy presence for the stats screen.
 *
 * Same as cFEStateLobbyMenu::publishPresence but with LOCID 5: BuddyMan::setPresence(BuddyMan, 1, 5, 0, 0, 0). cFEStateStats's virtual slot 32,
 * called from cFEStateStats::onGainTransition.
 */
void cFEStateStats::publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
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
/**
 * Runs one frame of the stats screen: only the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateStats::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onWidgetCreate__13cFEStateStatsP8cUIThing);
#ifdef SKIP_ASM
static inline int IsHash_001C2F00(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the stats screen's widgets as the screen creates them.
 *
 * "EventList" and "CourseList" lose attribute bit 0 and get the colour (1, 0, 0, 0) (setColour); the arrows, "rankhl",
 * "sliderbox", "slider" and "Title" are hidden or shown (setVisible: "rankhl", "sliderbox", "slider", "Title" shown,
 * the four arrows hidden). "Txt_Overal", "Txt_Race" and "Txt_FreeStyle" get setFocus(1). "HeadingsMenu",
 * "EventsMenu", "CoursesMenu" and "ResultsMenu" become mpMenus[0..3] (the events and courses menus with
 * mAttrMenu.mDisableDirSound (bit 3) set, the results menu scrollable by 10 rows on input map 1). Every
 * "resultsItem0%d", "pointsItem0%d" and "personaItem0%d" row (0-9) is shown.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateStats::onWidgetCreate(cUIThing* obj)
{
    if (IsHash_001C2F00(obj->mHashName, "EventList") || IsHash_001C2F00(obj->mHashName, "CourseList")) {
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        obj->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    } else if (IsHash_001C2F00(obj->mHashName, "EventLeftArrow")) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, "rankhl")) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, "EventRightArrow")) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, "CourseLeftArrow")) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, "CourseRightArrow")) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, "sliderbox")) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, "slider")) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, "Txt_Overal")) {
        obj->setFocus(1);
    } else if (IsHash_001C2F00(obj->mHashName, "Txt_Race")) {
        obj->setFocus(1);
    } else if (IsHash_001C2F00(obj->mHashName, "Txt_FreeStyle")) {
        obj->setFocus(1);
    } else if (IsHash_001C2F00(obj->mHashName, "Title")) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, "HeadingsMenu")) {
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        obj->setFocus(1);
        mpMenus[0] = (cUIMenu*)obj;
    } else if (IsHash_001C2F00(obj->mHashName, "EventsMenu")) {
        mpMenus[1] = (cUIMenu*)obj;
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    } else if (IsHash_001C2F00(obj->mHashName, "CoursesMenu")) {
        mpMenus[2] = (cUIMenu*)obj;
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    } else if (IsHash_001C2F00(obj->mHashName, "ResultsMenu")) {
        ((cUIMenu*)obj)->setScrollableMenu(10);
        mpMenus[3] = (cUIMenu*)obj;
        ((cUIMenu*)obj)->setInputMap(1);
        mpMenus[3]->setFocus(1);
    } else {
        char buf[32];
        for (int i = 0; i < 10; i++) {
            sprintf(buf, "resultsItem0%d", i);
            if (IsHash_001C2F00(obj->mHashName, buf)) {
                obj->setVisible(1);
                break;
            }
            sprintf(buf, "pointsItem0%d", i);
            if (IsHash_001C2F00(obj->mHashName, buf)) {
                obj->setVisible(1);
                break;
            }
            sprintf(buf, "personaItem0%d", i);
            if (IsHash_001C2F00(obj->mHashName, buf)) {
                obj->setVisible(1);
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onGainTransition__13cFEStateStatsb);
#ifdef SKIP_ASM
/**
 * Prepares the stats screen when it gains focus: virtual slot 32 (cFEStateStats::publishPresence), then mode 0 the first time.
 *
 * @param bFirstTime  nonzero on the first transition (On Tour bFirstTime); selects the overall mode (cFEStateStats::setMode(self,
 *            0))
 * @return always 1
 */
bool cFEStateStats::onGainTransition(bool bFirstTime)
{
    publishPresence();
    if (bFirstTime != 0) {
        setMode(0);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillResultRows__13cFEStateStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
extern "C" void formatTime__13cFEStateStatsPci(cFEStateStats* self, char* buf, int v);
extern char str_sp_s __asm__("str_sp");

/**
 * Fills the ten rows of the high-score screen from LobbyMan's result list.
 *
 * Does nothing until mpScreen exists. Gets the result count (LobbyMan::getNumRankRows), resizes the "ResultsMenu" scroll range
 * (cUIMenu::setScrollableMenu; 1 when empty) when it changed, and starts at miFirstResult, pulled back so the last page
 * is full when there are more than 10. For each row it fills "personaItem0%i" with the name (entry + 8),
 * "resultsItem0%i" with entry + 4 printed by "%3d" and "pointsItem0%i" with the score printed as a time by
 * cFEStateStats::formatTime when mbShowTime is set, else by "%d" (entry and score from LobbyMan::getRankRow). Rows past the end get
 * str_sp in all three texts, which are then set without the null checks used for filled rows.
 *
 */
void cFEStateStats::fillResultRows()
{
    char name[32];
    char txt[64];
    int score;
    int secondStat;
    if (mpScreen != 0) {
        int n = LobbyMan_mLobbyMan->getNumRankRows();
        cUIMenu* obj = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("ResultsMenu")));
        if (obj != 0) {
            if (obj->mScrollItemNum != n) {
                obj->setScrollableMenu(n);
                if (n == 0) {
                    obj->setScrollableMenu(1);
                }
            }
        }
        int idx = miFirstResult;
        if (n >= 11) {
            if (n - idx <= 10 - 1) {
                idx = n - 10;
            }
        }
        int i;
        int* pb;
        int* pa;
        pa = &score;
        pb = &secondStat;
        for (i = 0; i < 10; i++, idx++) {
            sprintf(name, "personaItem0%i", i);
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            sprintf(name, "resultsItem0%i", i);
            cUIText* resultsText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            sprintf(name, "pointsItem0%i", i);
            cUIText* pointsText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            char* entry = (char*)LobbyMan_mLobbyMan->getRankRow(idx, pa, pb);
            if (entry != 0 && n > 0) {
                if (pointsText != 0) {
                    if (mbShowTime != 0) {
                        formatTime(txt, score);
                    } else {
                        sprintf(txt, "%d", score);
                    }
                    pointsText->setAsciiString(txt);
                }
                if (uiText != 0) {
                    uiText->setAsciiString(entry + 8);
                }
                if (resultsText != 0) {
                    sprintf(txt, "% 3d:", *(int*)(entry + 4));
                    resultsText->setAsciiString(txt);
                }
            } else {
                resultsText->setAsciiString(&str_sp_s);
                pointsText->setAsciiString(&str_sp_s);
                uiText->setAsciiString(&str_sp_s);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillHelpPopup__13cFEStateStatsP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the high-score screen (cFEStateStats's vtable slot 25).
 *
 * Sets 5 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP249HighScore" (muiScreenName), the description
 * "kT_HELP249HighScoreMessages" and the options "Change highlight" (icon 3), "Toggle highlight" (4),
 * "kT_BTNEAMessenger" (2), "kT_HELP249ScrollScore" (8) and "kT_HELPCmnPrevious" (1) via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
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
extern "C" void cFEStateNet_onWidgetEvent_3668(void* self, void* w, int msg) __asm__("onWidgetEvent__11cFEStateNetP8cUIThingUi");
extern "C" void cUIThing_getAbsPosition_3668(void* w, void* pos) __asm__("getAbsPosition__8cUIThingP8t3Vector");

// The stats screen's widgets as retail calls them (PS2 build; the host uses cUIThing).
class cObj_3668 {
public:
    int pad[2];
    virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08();
    virtual void setVisible(int on);
    virtual void v10();
    virtual void setColour(const tARGB& colour);
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16();
    virtual void v17(); virtual void v18(); virtual void v19();
    virtual void getSize(t3Vector* out);
};

// Same slot-9 setVisible, declared with other return types so the two highlight-off arms are not cross-jumped.
class cObjB_3668 {
public:
    int pad[2];
    virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08();
    virtual float setVisible(int on);
};

class cObjC_3668 {
public:
    int pad[2];
    virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08();
    virtual double setVisible(int on);
};

#if RETAIL_VTABLES
static inline cObj_3668* getObj_3668(cUIState* self, char* name)
{
    return (cObj_3668*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

static inline int isButton_3668(cObj_3668* w, char* name)
{
    int id = ((cUIThing*)w)->mHashName;
    return id == GetHashValue32(name);
}
#else
static inline cUIThing* getObj_3668(cUIState* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

static inline int isButton_3668(cUIThing* w, char* name)
{
    return w->mHashName == GetHashValue32(name);
}
#endif /* RETAIL_VTABLES */

/**
 * Handles the stats screen's widget events: the event and course lists, the mode headings and the result rows.
 *
 * kONPREV returns to cFEStateOnlineMainMenu. kONCHANGE on "EventList" calls cFEStateStats::fillCourseList, on "CourseList" picks the
 * course (cFEStateStats::requestResults with the selected id) and refills the rows; it then falls through into kONGAINFOCUS.
 * kONGAINFOCUS on "Txt_Overal" / "Txt_Race" / "Txt_FreeStyle" selects mode 0 / 1 / 2 (cFEStateStats::setMode); on "EventList" /
 * "CourseList" whitens the list and shows its arrows and highlight ("event_hl" / "course_hl"); on "resultsItem0%d" row
 * i moves "rankhl" next to the row (x - 40, y - height + 14), shows it and shows result i + miFirstResult
 * (cFEStateStats::placeScrollSlider). kONLOSEFOCUS restores white on the current mode's heading and, on the lists, sets colour (1, 0, 0,
 * 0) and hides the arrows and highlight. kONMISC calls cFEStateNet::openMessenger unless mAttrState bits 1-2 are set; kONNEXT is
 * ignored. Events 9, 1, 2 and any other also go to the cFEStateNet handler (cFEStateNet::onWidgetEvent).
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateStats::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
#if RETAIL_VTABLES
    cObj_3668* w = (cObj_3668*)pWidget;
    cObj_3668* shownObj;
    cObjB_3668* hiddenObj;
#else
    cUIThing* w = pWidget;
    cUIThing* shownObj;
    cUIThing* hiddenObj;
#endif /* RETAIL_VTABLES */
    if (w == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONPREV:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0)
            cFEStateOnlineMainMenu(mpEngine));
        return;
    case cUIState::kONCHANGE:
        if (isButton_3668(w, "EventList")) {
            fillCourseList();
        } else if (isButton_3668(w, "CourseList")) {
            requestResults(((cUIListBox*)w)->getCurrentEntryData());
            fillResultRows();
        }
    case cUIState::kONGAINFOCUS:
        if (mpScreen == 0) {
            return;
        }
        if (isButton_3668(w, "Txt_Overal")) {
            setMode(0);
        } else if (isButton_3668(w, "Txt_FreeStyle")) {
            setMode(2);
        } else if (isButton_3668(w, "Txt_Race")) {
            setMode(1);
        } else if (isButton_3668(w, "EventList")) {
            w->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
            shownObj = getObj_3668(this, "EventRightArrow");
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, "EventLeftArrow");
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, "event_hl");
            shownObj->setVisible(1);
        } else if (isButton_3668(w, "CourseList")) {
            w->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
            shownObj = getObj_3668(this, "CourseRightArrow");
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, "CourseLeftArrow");
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, "course_hl");
            shownObj->setVisible(1);
        } else {
            char buf[0x20];
            for (int i = 0; i < 10; i++) {
                sprintf(buf, "resultsItem0%d", i);
                if (isButton_3668(w, buf)) {
                    t3Vector pos;
                    t3Vector size;
#if RETAIL_VTABLES
                    cObj_3668* rankHighlight = getObj_3668(this, "rankhl");
#else
                    cUIThing* rankHighlight = getObj_3668(this, "rankhl");
#endif /* RETAIL_VTABLES */
                    cUIThing_getAbsPosition_3668(w, &pos);
                    w->getSize(&size);
                    pos.y = pos.y - size.y + 14.0f;
                    pos.x = pos.x + -40.0f;
                    ((cUIThing*)rankHighlight)->mPosition = pos;
                    rankHighlight->setVisible(1);
                    placeScrollSlider(i + miFirstResult, LobbyMan_mLobbyMan->getNumRankRows());
                    break;
                }
            }
        }
        break;
    case cUIState::kONLOSEFOCUS:
        if (isButton_3668(w, "Txt_Overal")) {
            if (miMode != 0) {
                break;
            }
            w->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isButton_3668(w, "Txt_FreeStyle")) {
            if (miMode != 2) {
                break;
            }
            w->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isButton_3668(w, "Txt_Race")) {
            if (miMode != 1) {
                break;
            }
            w->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isButton_3668(w, "EventList")) {
            w->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
#if RETAIL_VTABLES
            hiddenObj = (cObjB_3668*)getObj_3668(this, "EventRightArrow");
            hiddenObj->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, "EventLeftArrow");
            hiddenObj->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, "event_hl");
            hiddenObj->setVisible(0);
#else
            hiddenObj = getObj_3668(this, "EventRightArrow");
            hiddenObj->setVisible(0);
            hiddenObj = getObj_3668(this, "EventLeftArrow");
            hiddenObj->setVisible(0);
            hiddenObj = getObj_3668(this, "event_hl");
            hiddenObj->setVisible(0);
#endif /* RETAIL_VTABLES */
        } else if (isButton_3668(w, "CourseList")) {
            w->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
#if RETAIL_VTABLES
            hiddenObj = (cObjB_3668*)getObj_3668(this, "CourseRightArrow");
            ((cObjC_3668*)hiddenObj)->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, "CourseLeftArrow");
            ((cObjC_3668*)hiddenObj)->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, "course_hl");
            ((cObjC_3668*)hiddenObj)->setVisible(0);
#else
            hiddenObj = getObj_3668(this, "CourseRightArrow");
            hiddenObj->setVisible(0);
            hiddenObj = getObj_3668(this, "CourseLeftArrow");
            hiddenObj->setVisible(0);
            hiddenObj = getObj_3668(this, "course_hl");
            hiddenObj->setVisible(0);
#endif /* RETAIL_VTABLES */
        }
        break;
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            openMessenger();
        }
        return;
    case cUIState::kONNEXT:
        return;
    default:
        goto other;
    }
    cFEStateNet_onWidgetEvent_3668(((char*)this), w, msg);
    return;
other:
    cFEStateNet_onWidgetEvent_3668(((char*)this), w, msg);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", placeScrollSlider__13cFEStateStatsii);
#ifdef SKIP_ASM
struct cUIText;


/**
 * Positions the high-score screen's scroll slider for row @p pos of @p count.
 *
 * Does nothing without mpScreen, when pos < 0, pos > count or count <= 0, or when "sliderbox" (the track) or "slider"
 * (the thumb) is missing. The thumb's mPosition.y becomes track y + pos * (track height - 17) / (count - 1, or 1 for a
 * single row) + 20, height taken from the track's getSize (virtual slot 20). Both widgets are then shown
 * (setVisible(1)).
 *
 * @param pos  the row the slider should point at
 * @param count  the number of rows
 */
void cFEStateStats::placeScrollSlider(int pos, int count)
{
    if (mpScreen == 0) return;
    if (pos < 0) return;
    if (count < pos) return;
    if (count <= 0) return;
    cUIThing* track = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("sliderbox"));
    cUIThing* thumb = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("slider"));
    if (thumb == 0) return;
    if (track == 0) return;
    t3Vector size;
    track->getSize(&size);
    t3Vector trackPos = track->mPosition;
    float fpos = (float)pos;
    if (count >= 2) count--;
    float step = (size.y + -17.0f) / (float)count;
    t3Vector np = thumb->mPosition;
    np.y = trackPos.y + fpos * step + 20.0f;
    thumb->mPosition = np;
    thumb->setVisible(1);
    track->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", setMode__13cFEStateStatsi);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void showEventPickers__13cFEStateStatsi(cFEStateStats* self, int on);
extern "C" void fillEventList__13cFEStateStats(cFEStateStats* self);
extern "C" void requestResults__13cFEStateStatsi(cFEStateStats* self, int idx);

static inline cUIText* Find_001C3EE8(cUIState* self, char* name)
{
    return (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Switches the high-score screen between overall (0), race (1) and freestyle (2) results.
 *
 * Stores @p mode in miMode (remembering whether it changed) and, once mpScreen exists: sets "Txt_Overal", "Txt_Race"
 * and "Txt_FreeStyle" to white (virtual slot 11; all three get the same colour in every mode), shows only the matching
 * highlight ("Overal_hl", "Race_hl", "Freestyle_hl") and sets "Txt_TimePoints" to "kT_OVRCMNTime" for race or
 * "kT_OVRCMNPoints" otherwise. mbShowTime becomes 1 for race and 0 otherwise. Race and freestyle show the event and
 * course widgets (cFEStateStats::showEventPickers with 1) and refill the event list (cFEStateStats::fillEventList) when the mode changed; overall hides
 * them and calls cFEStateStats::requestResults(self, 0).
 *
 * @param mode  0 overall, 1 race, 2 freestyle
 */
void cFEStateStats::setMode(int mode)
{
    int changed = miMode != mode;
    miMode = mode;
    if (mpScreen == 0) {
        return;
    }
    cUIText* widget;
    switch (mode) {
    case 2:
        mbShowTime = 0;
        showEventPickers(1);
        widget = Find_001C3EE8(this, "Txt_FreeStyle");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Txt_Overal");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Txt_Race");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Overal_hl");
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, "Race_hl");
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, "Freestyle_hl");
        if (widget != 0) {
            widget->setVisible(1);
        }
        {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Txt_TimePoints"));
            if (uiText != 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPoints"));
            }
        }
        if (changed) {
            fillEventList();
        }
        break;
    case 0:
        mbShowTime = 0;
        showEventPickers(0);
        widget = Find_001C3EE8(this, "Txt_Overal");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Txt_FreeStyle");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Txt_Race");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Overal_hl");
        if (widget != 0) {
            widget->setVisible(1);
        }
        widget = Find_001C3EE8(this, "Race_hl");
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, "Freestyle_hl");
        if (widget != 0) {
            widget->setVisible(0);
        }
        {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Txt_TimePoints"));
            if (uiText != 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPoints"));
            }
        }
        requestResults(0);
        break;
    case 1:
        mbShowTime = 1;
        showEventPickers(1);
        widget = Find_001C3EE8(this, "Txt_Race");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Txt_Overal");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Txt_FreeStyle");
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, "Overal_hl");
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, "Race_hl");
        if (widget != 0) {
            widget->setVisible(1);
        }
        widget = Find_001C3EE8(this, "Freestyle_hl");
        if (widget != 0) {
            widget->setVisible(0);
        }
        {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Txt_TimePoints"));
            if (uiText != 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTime"));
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
static inline void Show_001C4538(cUIState* self, char* name, int on)
{
    cUIThing* o = (cUIThing*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
    if (o != 0) {
        o->setVisible(on);
    }
}

/**
 * Shows or hides the event and course pickers of the high-score screen.
 *
 * Once mpScreen exists, calls virtual slot 9 with @p on on "Txt_event", "EventsMenu", "EventList", "txt_Course",
 * "CoursesMenu", "CourseList", "coursebox" and "eventbox" when found; when hiding it also hides "event_hl" and
 * "course_hl".
 *
 * @param on  1 to show, 0 to hide
 */
void cFEStateStats::showEventPickers(int on)
{
    if (mpScreen == 0) {
        return;
    }
    Show_001C4538(this, "Txt_event", on);
    Show_001C4538(this, "EventsMenu", on);
    Show_001C4538(this, "EventList", on);
    Show_001C4538(this, "txt_Course", on);
    Show_001C4538(this, "CoursesMenu", on);
    Show_001C4538(this, "CourseList", on);
    Show_001C4538(this, "coursebox", on);
    Show_001C4538(this, "eventbox", on);
    if (on == 0) {
        Show_001C4538(this, "event_hl", 0);
        Show_001C4538(this, "course_hl", 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", fillEventList__13cFEStateStats);
#ifdef SKIP_ASM
extern "C" void fillCourseList__13cFEStateStats(cFEStateStats* self);

/**
 * Refills the high-score screen's "EventList" box with the events of the current mode.
 *
 * Does nothing when the box is missing. Mode 0 clears it (cUIListBox::deleteAllEntries) and calls slot 8 with 1. Mode 1 clears it,
 * calls slot 8 with 0 and adds the 2 event ids of cFEStateStats::raceEventIds; mode 2 does the same with the 4 ids of
 * cFEStateStats::freestyleEventIds. Id 4 is added as "kT_CMNBackCountry" by string id, the others by the name
 * cBENewRaceInterface::getModeName1 returns from cBE_getInterface kind
 * 0; each entry's data is its id. Modes 1 and 2 then call cFEStateStats::fillCourseList.
 */
void cFEStateStats::fillEventList()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("EventList"));
    if (box == 0) {
        return;
    }
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    switch (miMode) {
    case 0:
        box->deleteAllEntries();
        box->setStatic(1);
        break;
    case 1:
        box->deleteAllEntries();
        box->setStatic(0);
        for (int i = 0; i < 2; i++) {
            int id = cFEStateStats::raceEventIds[i];
            if (id == 4) {
                addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNBackCountry"), 4);
            } else {
                box->addEntryByAsciiString((const char*)iface->getModeName1(id), id);
            }
        }
        fillCourseList();
        break;
    case 2:
        box->deleteAllEntries();
        box->setStatic(0);
        for (int j = 0; j < 4; j++) {
            int id = cFEStateStats::freestyleEventIds[j];
            if (id == 4) {
                addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNBackCountry"), 4);
            } else {
                box->addEntryByAsciiString((const char*)iface->getModeName1(id), id);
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
struct cUIText;


/**
 * Refills the high-score screen's "CourseList" with the courses of the selected event and asks for the first one's
 * results.
 *
 * Reads the selected "EventList" entry's data (the event key), clears "CourseList" (cUIListBox::deleteAllEntries) and
 * walks the 29 entries of cFEStateStats_courseTable: each with that miEvent and miMode is added with its location name
 * (cBENewRaceInterface::getLocationName on cBE_getInterface kind 0) and its miRankSlot. When the first match's
 * miRankSlot is in 0..28 it requests those results (cFEStateStats::requestResults), selects course 0 and row 0 of
 * "ResultsMenu". Finally redraws the rows (cFEStateStats::fillResultRows). Likely bug: with no matching entry the
 * first-match copy is never written, so the range test reads an uninitialised local. Returns early when either list box
 * is missing.
 */
void cFEStateStats::fillCourseList()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EventList"));
    if (box == 0) {
        return;
    }
    int key = getCurrentEntryData__C10cUIListBox(box);
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("CourseList"));
    if (box == 0) {
        return;
    }
    deleteAllEntries__10cUIListBox(box);
    int found = 0;
    sStatsCourseEntry first;
    int i;
    for (i = 0; i < 29; i++) {
        sStatsCourseEntry courseEntry = cFEStateStats_courseTable[i];
        if (courseEntry.miEvent == key && courseEntry.miMode == miMode) {
            cUIListBox_addEntryByAsciiString(box, (const char*)iface->getLocationName(courseEntry.miLocation),
                                             courseEntry.miRankSlot);
            if (!found) {
                first = courseEntry;
                found = 1;
            }
        }
    }
    if (first.miRankSlot >= 0) {
        if (first.miRankSlot < 29) {
            requestResults(first.miRankSlot);
            setCurrentEntryByIndex__10cUIListBoxi(box, 0);
            ((cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ResultsMenu")))->setSelectedByIndex(0);
        }
    }
    fillResultRows();
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", requestResults__13cFEStateStatsi);
#ifdef SKIP_ASM
/**
 * Resets the results scroll offset (miFirstResult = 0) and asks LobbyMan for the results of @p slot (LobbyMan::selectRankList).
 *
 * @param slot  the course / ranking id whose results to fetch
 */
void cFEStateStats::requestResults(int slot)
{
    miFirstResult = 0;
    LobbyMan_mLobbyMan->selectRankList(slot);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onWidgetMenu__13cFEStateStatsP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Handles a menu event on the stats screen: scrolling the results refills the rows.
 *
 * kSCROLLUPDATE stores @p index in miFirstResult and refills the rows (cFEStateStats::fillResultRows); kONNEXT is refused.
 *
 * @param pMenu  the menu (On Tour pMenu); not used
 * @param Event  the menu event (On Tour Event)
 * @param index  the menu's new index (On Tour index): the first result row shown
 * @return 0x100 for kONNEXT, otherwise 0x101
 */
int cFEStateStats::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
        return 0x100;
    case cUIMenu::kSCROLLUPDATE:
        miFirstResult = index;
        this->fillResultRows();
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", onInputAlways__13cFEStateStatsP8cUIInput);
#ifdef SKIP_ASM
extern "C" void focusNextMenu__13cFEStateStats(cFEStateStats* self);
extern "C" void focusPrevMenu__13cFEStateStats(cFEStateStats* self);

/**
 * Handles raw input on the stats screen: up and down move the focus between its menus.
 *
 * After the cUIState handler, when the input is up, down, right or left (isUp / isDown / isRight / isLeft, virtual
 * slots 17-20) and miFocusMenu < 3, up calls focusPrevMenu and down focusNextMenu; left and right are tested but do
 * nothing.
 *
 * @param pInput  the UI input (On Tour cUIInput* pInput)
 */
void cFEStateStats::onInputAlways(cUIInput* pInput)
{
    cUIState::onInputAlways(pInput);
    if ((pInput->isUp() || pInput->isDown() || pInput->isRight() || pInput->isLeft()) && miFocusMenu < 3) {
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
/**
 * Handles net events for the high-score screen (cFEStateStats's vtable slot 31): 0xE1 (results arrived) redraws.
 *
 * On kNetEvent_RankListUpdate it refills the rows (cFEStateStats::fillResultRows) and selects row 0 of mpMenus[3] ("ResultsMenu");
 * anything else goes to cFEStateNet::onNetEvent.
 *
 * @param msg   the net event id
 * @param data  the event's data, passed on to cFEStateNet::onNetEvent
 * @return 0 for kNetEvent_RankListUpdate, else cFEStateNet::onNetEvent's result
 */
int cFEStateStats::onNetEvent(int msg, void* data)
{
    if (msg == kNetEvent_RankListUpdate) {
        fillResultRows();
        mpMenus[3]->setSelectedByIndex(0);
        return 0;
    }
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", focusNextMenu__13cFEStateStats);
#ifdef SKIP_ASM
/**
 * Moves the high-score screen's focus to the next menu (down), skipping menus that cannot take it.
 *
 * Plays the UI sound (the engine's sound object at mpEngine + 0x14, or gUISoundNull; its virtual slot 2 with 1). Unless
 * the focus is on menu 3, the focused mpMenus entry gets virtual slot 7 with 0. miFocusMenu then steps forward,
 * wrapping 4 to 0. Menu 3 ("ResultsMenu") is given slot 7 with 1 and skipped by calling itself again; menus 0-2 take
 * the focus (slot 7 with 1) only when bit 6 of their flags word (+0x14) is set, otherwise it recurses (playing the
 * sound again). Likely bug: it never returns if no menu 0-2 has bit 6 set.
 */
void cFEStateStats::focusNextMenu()
{
    cUISoundInterface* snd = mpEngine->mpSound;
    if (snd == 0) snd = &gUISoundNull;
    if (snd != 0) {
        snd->playSound(1);
    }
    if (miFocusMenu != 3) {
        mpMenus[miFocusMenu]->setFocus(0);
    }
    miFocusMenu += 1;
    if (miFocusMenu >= 4) {
        miFocusMenu = 0;
    }
    if (miFocusMenu == 3) {
        mpMenus[3]->setFocus(1);
        focusNextMenu();
    } else {
        cUIMenu* item = mpMenus[miFocusMenu];
        if (item->mAttr.isVisible()) {
            item->setFocus(1);
        } else {
            focusNextMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", focusPrevMenu__13cFEStateStats);
#ifdef SKIP_ASM
/**
 * Moves the high-score screen's focus to the previous menu (up), skipping menus that cannot take it.
 *
 * The mirror of cFEStateStats::focusNextMenu: miFocusMenu steps back, wrapping from 0 (unsigned underflow) to 3; menu 3 is shown and
 * skipped, menus 0-2 need bit 6 of their flags word, otherwise it recurses.
 */
void cFEStateStats::focusPrevMenu()
{
    cUISoundInterface* snd = mpEngine->mpSound;
    if (snd == 0) snd = &gUISoundNull;
    if (snd != 0) {
        snd->playSound(1);
    }
    if (miFocusMenu != 3) {
        mpMenus[miFocusMenu]->setFocus(0);
    }
    miFocusMenu -= 1;
    if (miFocusMenu >= 4) {
        miFocusMenu = 3;
    }
    if (miFocusMenu == 3) {
        mpMenus[3]->setFocus(1);
        focusPrevMenu();
    } else {
        cUIMenu* item = mpMenus[miFocusMenu];
        if (item->mAttr.isVisible()) {
            item->setFocus(1);
        } else {
            focusPrevMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatestats", formatTime__13cFEStateStatsPci);
#ifdef SKIP_ASM
/**
 * Formats a frame count (60 per second) as a time.
 *
 * Seconds = frames / 60; milliseconds come from the fractional part. Prints hours, minutes, seconds and milliseconds as
 * "%02d" groups (str_pct_02d_pct_02d_pct_02d_pct_02d) when there is at least one hour, else minutes, seconds and
 * milliseconds (str_pct_02d_pct_02d_pct_02d).
 *
 * @param buf  the output text buffer
 * @param frames  the time in 1/60 s frames
 */
void cFEStateStats::formatTime(char* buf, int frames)
{
    float seconds = frames * (1.0f / 60.0f);
    int ms = (int)((seconds - (int)seconds) * 1000.0f);
    int secs = (int)seconds;
    int mins = secs / 60;
    int hours = mins / 60;
    secs -= mins * 60;
    mins -= hours * 60;
    if (hours > 0) {
        sprintf(buf, "%02d:%02d:%02d.%02d", hours, mins, secs, ms);
    } else {
        sprintf(buf, "%02d:%02d.%02d", mins, secs, ms);
    }
}
#endif
