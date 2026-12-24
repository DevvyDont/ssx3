#ifndef FE_FESTATECAREERSTATS_H
#define FE_FESTATECAREERSTATS_H
#pragma interface

// cFEStateCareerStats: the career stats screen (a cFEState); cFEReal creates it with cMemMan_alloc(0x78, "cFEStateCareerStats").
// Size 0x78 [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"

struct cListNode;
struct cUIEngine;
struct cUIScreen;
struct cUIState;

struct cFEStateCareerStats : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStateCareerStats
    int mStatsState;                 // 0x048 [O]
    int mTopHighlightNumber;         // 0x04C [O]
    int mTopRaceEvent;               // 0x050 [O]
    int mTopFreestyleEvent;          // 0x054 [O]
    int mTotalRaceEvent;             // 0x058 [O]
    int mTotalOwnedRaceEvent;        // 0x05C [O]
    unsigned int mbitOwnedRaceMedal; // 0x060 [O]
    unsigned int mbitOpenedRace;     // 0x064 [O]
    int mTotalFreestyleEvent;        // 0x068 [O]
    int mTotalOwnedFSEvent;          // 0x06C [O]
    unsigned int mbitOwnedFSMedal;   // 0x070 [O]
    unsigned int mbitOpenedFS;       // 0x074 [O]

    // The tab mStatsState shows. [O] On Tour's anonymous enum in cFEStateCareerStats, names and values; [U] retail's
    // setupLayout / setupMenuFocus show the "highlights", "race_platinum", "freestyle_platinum" and "ridersbest"
    // panels for 0-3 in this order.
    enum {
        kCareerStats_Highlights = 0,
        kCareerStats_Race_PlatMedals = 1,
        kCareerStats_FS_PlatMedals = 2,
        kCareerStats_RidersBest = 3
    };

    // Methods bound to their retail symbols by asm labels.
    cFEStateCareerStats(cUIEngine* engine) __asm__("cFEStateCareerStats_cFEStateCareerStats");
    cFEStateCareerStats() __asm__("cFEStateCareerStats_cFEStateCareerStats1");   // the engine-less copy
    void setupLayout() __asm__("cFEStateCareerStats_setupLayout");
    void setupMenuFocus(int menu) __asm__("cFEStateCareerStats_setupMenuFocus");
    void setupHighlightsList() __asm__("cFEStateCareerStats_setupHighlightsList");
    void setupRacePlatinumMedalsList() __asm__("cFEStateCareerStats_setupRacePlatinumMedalsList");
    void setupFSPlatinumMedalsList() __asm__("cFEStateCareerStats_setupFSPlatinumMedalsList");
    void setTextSafe(char* name, const char* str) __asm__("cFEStateCareerStats_setTextSafe");
    void setupRidersBest() __asm__("cFEStateCareerStats_setupRidersBest");
    int getOwnedMedalByith(unsigned int mask, int n, int count) __asm__("cFEStateCareerStats_getOwnedMedalByith");
    void initTotalEventMedal() __asm__("cFEStateCareerStats_initTotalEventMedal");
    virtual ~cFEStateCareerStats();   // g++'s own symbol _$_19cFEStateCareerStats (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFEStateCareerStats_onCreateScreen");
    virtual bool onGainTransition(bool on) __asm__("cFEStateCareerStats_onGainTransition");
    virtual void onGainFocus(cUIState*) __asm__("cFEStateCareerStats_onGainFocus");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
        __asm__("cFEStateCareerStats_onWidgetMenu");
    virtual void onWidgetEvent(cUIThing* item, unsigned int msg) __asm__("cFEStateCareerStats_onWidgetEvent");
    virtual bool onInputBegin(cUIInput* w) __asm__("cFEStateCareerStats_onInputBegin");

    static char* highlightTextIdTable[] __asm__("cFEStateCareerStats_highlightTextIdTable");
    static int freestyleLocationTable[] __asm__("cFEStateCareerStats_freestyleLocationTable");
    static int raceLocationTable[] __asm__("cFEStateCareerStats_raceLocationTable");
    static int racePeakTable[] __asm__("cFEStateCareerStats_racePeakTable");
    static unsigned int highlightTrickTypeTable[] __asm__("cFEStateCareerStats_highlightTrickTypeTable");
};

CHECK_OFFSET(cFEStateCareerStats, mStatsState, 0x048);
CHECK_OFFSET(cFEStateCareerStats, mTopHighlightNumber, 0x04C);
CHECK_OFFSET(cFEStateCareerStats, mTopRaceEvent, 0x050);
CHECK_OFFSET(cFEStateCareerStats, mTopFreestyleEvent, 0x054);
CHECK_OFFSET(cFEStateCareerStats, mTotalRaceEvent, 0x058);
CHECK_OFFSET(cFEStateCareerStats, mTotalOwnedRaceEvent, 0x05C);
CHECK_OFFSET(cFEStateCareerStats, mbitOwnedRaceMedal, 0x060);
CHECK_OFFSET(cFEStateCareerStats, mbitOpenedRace, 0x064);
CHECK_OFFSET(cFEStateCareerStats, mTotalFreestyleEvent, 0x068);
CHECK_OFFSET(cFEStateCareerStats, mTotalOwnedFSEvent, 0x06C);
CHECK_OFFSET(cFEStateCareerStats, mbitOwnedFSMedal, 0x070);
CHECK_OFFSET(cFEStateCareerStats, mbitOpenedFS, 0x074);
CHECK_SIZE(cFEStateCareerStats, 0x78);
RETAIL_VTABLE_ALIAS("_vt$19cFEStateCareerStats", "cFEStateCareerStats_vtbl")

#endif
