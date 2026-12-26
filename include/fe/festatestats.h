#ifndef FE_FESTATESTATS_H
#define FE_FESTATESTATS_H
#pragma interface

// cFEStateStats: the online rankings ("249Stats"): overall, or a mode's events and courses, ten results at a time.
// The names of its members are ours (On Tour has no such class): docs/classes/festatestats.md.

#include "layout.h"
#include "vtable.h"
#include "bool32.h"
#include "bx/hashvalue.h"
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"
#include "fe/festatenet.h"

struct cUIMenu;
struct cFEStateNetHelpPopup;

struct cFEStateStats : public cFEStateNet {
    enum { kStateID = 66 };
    enum eMode { kMODE_OVERALL = 0, kMODE_RACE = 1, kMODE_FREESTYLE = 2 };
    enum eMenu { kMENU_HEADINGS = 0, kMENU_EVENTS = 1, kMENU_COURSES = 2, kMENU_RESULTS = 3, kMENU_NUM = 4 };
    enum { kNumResultRows = 10, kNumCourses = 29 };

    cUIMenu* mpMenus[kMENU_NUM];    // 0x6D0
    int miMode;                     // 0x6E0
    unsigned int miFocusMenu;       // 0x6E4
    int miFirstResult;              // 0x6E8 the top row's result
    bool32 mbShowTime;              // 0x6EC a score is a time

    cFEStateStats(cUIEngine* pEngine);
    cFEStateStats();
    virtual ~cFEStateStats() {}

    cUIThing* getWidget(const char* name) { return mpScreen->getObjectByHashName(GetHashValue32(name)); }
    void showWidget(const char* name, int visible)
    {
        cUIThing* widget = getWidget(name);
        if (widget != 0) {
            widget->setVisible(visible);
        }
    }
    void setMode(int mode);     // (hides cUIState::setMode)
    void showEventPickers(int visible);
    void fillEventList();
    void fillCourseList();
    void requestResults(int rankList);
    void fillResultRows();
    void placeScrollSlider(int result, int count);
    void focusNextMenu();
    void focusPrevMenu();
    void formatTime(char* text, int frames);

    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* pWidget);
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onUpdate();
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index);
    virtual void onMenuGainFocus(cUIGroup*) {}
    virtual void onInputAlways(cUIInput* pInput);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event);
    virtual void fillHelpPopup(cFEStateNetHelpPopup* popup);
    virtual int onNetEvent(int msg, void* data);
    virtual void publishPresence();

    static int freestyleEventIds[] __asm__("cFEStateStats_freestyleEventIds");      // eBEGameMode, four
    static int raceEventIds[] __asm__("cFEStateStats_raceEventIds");                // two
};

CHECK_OFFSET(cFEStateStats, mpMenus, 0x6D0);
CHECK_OFFSET(cFEStateStats, miMode, 0x6E0);
CHECK_OFFSET(cFEStateStats, miFocusMenu, 0x6E4);
CHECK_OFFSET(cFEStateStats, miFirstResult, 0x6E8);
CHECK_OFFSET(cFEStateStats, mbShowTime, 0x6EC);
CHECK_SIZE(cFEStateStats, 0x6F0);
RETAIL_VTABLE_ALIAS("_vt$13cFEStateStats", "cFEStateStats_vtbl")

// A course that has a ranking (names ours).
struct tStatsCourse {
    int iRankList;                  // 0x0 the lobby server's list, also the place in the table
    int iLocation;                  // 0x4
    int iGameMode;                  // 0x8 eBEGameMode
    int iMode;                      // 0xC cFEStateStats::eMode
};

CHECK_SIZE(tStatsCourse, 0x10);

extern tStatsCourse cFEStateStats_courseTable[cFEStateStats::kNumCourses];

#endif /* FE_FESTATESTATS_H */
