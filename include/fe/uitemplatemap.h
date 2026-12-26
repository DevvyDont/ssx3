#ifndef FE_UITEMPLATEMAP_H
#define FE_UITEMPLATEMAP_H

// cUITemplate_MAP: the mountain's map with its peaks, events and tracks, what is unlocked and won, and the panel on the
// one chosen. Not a state itself: the event select (fe/festateload.h) and the transport (fe/ovstatetransport.h) each
// have one and pass their events on to it. docs/classes/uitemplatemap.md has the evidence for the layout and the names.

#include "layout.h"
#include "bool32.h"
#include "bx/hashvalue.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"

struct cUIIcon;
struct cUIScreen;
struct cUIState;

// One event of the map. The tables of a peak's events (fe/ovstates.h) are arrays of it.
struct tMapLocation {
    int location;                   // 0x00 eBELocationID
    int gameMode;                   // 0x04 eBEGameMode
    int gameEvent;                  // 0x08 eBEGameEvent
    int disableInSingleEvent;       // 0x0C not on the front end's map
    int useLocationAsLabel;         // 0x10 the row shows the location's name, else labelName
    char labelName[30];             // 0x14
    char eventDescriptionStr[35];   // 0x32 the help text's key
    char pathName[20];              // 0x55 the way down on the map (showEventPath)
    char unk_69[0x3];               // 0x69 padding
};

CHECK_OFFSET(tMapLocation, location, 0x00);
CHECK_OFFSET(tMapLocation, gameMode, 0x04);
CHECK_OFFSET(tMapLocation, gameEvent, 0x08);
CHECK_OFFSET(tMapLocation, disableInSingleEvent, 0x0C);
CHECK_OFFSET(tMapLocation, useLocationAsLabel, 0x10);
CHECK_OFFSET(tMapLocation, labelName, 0x14);
CHECK_OFFSET(tMapLocation, eventDescriptionStr, 0x32);
CHECK_OFFSET(tMapLocation, pathName, 0x55);
CHECK_OFFSET(tMapLocation, unk_69, 0x69);
CHECK_SIZE(tMapLocation, 0x6C);

struct cUITemplate_MAP {
    // From kMAPSTYLE_PAUSE_MAP on it is a map opened on the mountain, with the career's progress.
    enum eMapStyle {
        kMAPSTYLE_FE_SELECTPEAKEVENT = 0, kMAPSTYLE_BE_SELECTPEAKEVENT = 1, kMAPSTYLE_PAUSE_MAP = 2,
        kMAPSTYLE_TRANSPORT = 3, kMAPSTYLE_EOE_TRANSPORT = 4
    };
    enum eMapFEStartPoint { kMAPFESTARTPOINT_PEAK = 0, kMAPFESTARTPOINT_LOCATION = 1 };
    enum eMapPicTypes { kMAP_NONE = 0, kMAP_3PEAK = 1, kMAP_PEAKA = 2, kMAP_PEAKB = 3, kMAP_PEAKC = 4 };
    enum eMapPopupType { kMAPPOPUP_TRANSPORT = 0, kMAPPOPUP_TRANSPORT_NOMONEY = 1 };
    enum eMapSelectableEvent {
        kMAPEVENT_RACE = 0, kMAPEVENT_FREESTYLE = 1, kMAPEVENT_FREERIDE = 2, kMAPEVENT_EARNINGS = 3
    };
    enum eMapState { kMAPSTATE_SELECTPEAK = 0, kMAPSTATE_SELECTGOAL = 1, kMAPSTATE_SELECTLOCATION = 2 };

    // How many events a peak has of each kind (names ours). The third peak has one race less.
    enum { kNumRaces = 4, kNumRacesPeak3 = 3, kNumFreestyle = 5, kNumFreeride = 8 };

    int mShowInfo;                          // 0x000 the info is shown, not the map alone
    int mbPeakUnlocked[3];                  // 0x004
    int mbEventUnlocked[4];                 // 0x010 by eMapSelectableEvent
    int mbLocationUnlocked[3][3][8];        // 0x020 [peak][eMapSelectableEvent][row]
    int mbLocationEventCompleted[3][3][8];  // 0x140 the same
    tMapLocation mSelectedLocation;         // 0x260 the event picked last
    int mTransportPopupActive;              // 0x2CC the question whether to be taken there is up
    int mPopupType;                         // 0x2D0 eMapPopupType
    int mMapPicType;                        // 0x2D4 eMapPicTypes
    int mFEAsyncMapFileIndex;               // 0x2D8 the map picture's file
    int mMapTextureSet;                     // 0x2DC the picture is loaded and on mpMap
    float mMapPicAlpha;                     // 0x2E0 it fades in
    cUIIcon* mpMap;                         // 0x2E4
    cUIScreen* mpScreen;                    // 0x2E8
    cUIState* mpUIState;                    // 0x2EC the state that has this map
    int mScreenExiting;                     // 0x2F0

    void onCreateScreen(cUIScreen* screen, cUIState* pState);
    void onGainFocus();
    void onDestroyScreen();
    bool32 isMapEventLocked(int event, int peak) __asm__("cUITemplate_MAP_isMapEventLocked");
    void setupMenus();
    void setupEventUnlock();
    void setupPeakUnlock();
    void setupScreenExit();
    int onWidgetMenu(cUIMenu* pMenu, unsigned int event);
    void onUpdate();
    void setupLayout();
    void setupMenuFocus(int mapState);
    void setupMapPic();
    void setupPopup();
    void setupPeakInfo();
    unsigned short* getMedalStr(int medal);
    void setupPeakGoals();
    void showEventPath(char* pathName);
    void setWidgetHiliteColor(cUIText* pText, int unlocked) __asm__("cUITemplate_MAP_setWidgetHiliteColor");
    void setWidgetUnHiliteColor(cUIText* pText, int unlocked) __asm__("cUITemplate_MAP_setWidgetUnHiliteColor");
    void setupLocationInfo();
    void setShowInfo(int show) __asm__("cUITemplate_MAP_setShowInfo");
    void onWidgetCreate(cUIThing* pWidget);
    bool onGainTransition(bool on);
    bool isMapEventCompleted(tMapLocation mapLocation, int peak) __asm__("cUITemplate_MAP_isMapEventCompleted");
    bool onInputBegin(cUIInput* input);
    void onInputAlways(cUIInput* pInput);
    void init();

    // A widget of the screen by its name (ours).
    cUIThing* getWidget(const char* pName) { return (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(pName)); }
    cUIText* getText(const char* pName) { return (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(pName)); }
    cUIMenu* getMenu(const char* pName) { return (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32(pName)); }

    static int mMapFEStart __asm__("cUITemplate_MAP_mMapFEStart");
    static int mMapState __asm__("cUITemplate_MAP_mMapState");
    static int mPeak __asm__("cUITemplate_MAP_mPeak");
    static int mSelectedEvent __asm__("cUITemplate_MAP_mSelectedEvent");
    static unsigned int mMapStyle __asm__("cUITemplate_MAP_mMapStyle");
};

CHECK_OFFSET(cUITemplate_MAP, mShowInfo, 0x000);
CHECK_OFFSET(cUITemplate_MAP, mbPeakUnlocked, 0x004);
CHECK_OFFSET(cUITemplate_MAP, mbEventUnlocked, 0x010);
CHECK_OFFSET(cUITemplate_MAP, mbLocationUnlocked, 0x020);
CHECK_OFFSET(cUITemplate_MAP, mbLocationEventCompleted, 0x140);
CHECK_OFFSET(cUITemplate_MAP, mSelectedLocation, 0x260);
CHECK_OFFSET(cUITemplate_MAP, mTransportPopupActive, 0x2CC);
CHECK_OFFSET(cUITemplate_MAP, mPopupType, 0x2D0);
CHECK_OFFSET(cUITemplate_MAP, mMapPicType, 0x2D4);
CHECK_OFFSET(cUITemplate_MAP, mFEAsyncMapFileIndex, 0x2D8);
CHECK_OFFSET(cUITemplate_MAP, mMapTextureSet, 0x2DC);
CHECK_OFFSET(cUITemplate_MAP, mMapPicAlpha, 0x2E0);
CHECK_OFFSET(cUITemplate_MAP, mpMap, 0x2E4);
CHECK_OFFSET(cUITemplate_MAP, mpScreen, 0x2E8);
CHECK_OFFSET(cUITemplate_MAP, mpUIState, 0x2EC);
CHECK_OFFSET(cUITemplate_MAP, mScreenExiting, 0x2F0);
CHECK_SIZE(cUITemplate_MAP, 0x2F4);

extern "C" int cUITemplate_MAP_onWidgetEvent(void* tmpl, void* obj, int msg);

#endif /* FE_UITEMPLATEMAP_H */
