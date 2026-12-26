#ifndef FE_FESTATERULESELECT_H
#define FE_FESTATERULESELECT_H
#pragma interface

// cFEStateRuleSelect: the rules of a single player's event, a row each. docs/classes/festateruleselect.md has the
// evidence for the layouts and the names in this file.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"
#include "fe/festatenet.h" // tFEStateNetMsgList (cFEStateBraggingRights's cFEStateNet base)

struct cListNode;
struct cUIEngine;
struct cUIPair;
struct cUIScreen;
struct cUIState;

struct cFEStateRuleSelect : public cFEState {
    signed char* mpGameEventMapping; // 0x048
    int mCurrentMenuEnableState;     // 0x04C
    char mcArraySize;                // 0x050 the number of rows
    char mcRuleConflictRefTable[15]; // 0x051 by rule: how many rules that are on rule it out
    cUIPair* mpMenuItemTable[15];    // 0x060

    // The rules, by the bit of cBERules_mRules that updateBE sets (names ours, after tBEMyRules's).
    enum {
        kRule_None = 0,                 // "OK", the last row
        kRule_SuperAI = 1,
        kRule_AIHeadStart = 2,
        kRule_StartFullBoost = 3,
        kRule_UnlimitedBoost = 4,
        kRule_NoBoost = 5,
        kRule_KOBoostOnly = 6,
        kRule_NoUberTricks = 7,
        kRule_NoUberRails = 8,
        kRule_NoKnockDowns = 9,
        kRule_NoIconMultiplier = 10,
        kRule_NoIconPoints = 11,
        kRule_NoIconPowerUp = 12,
        kRule_NoCheckPoints = 13,
        kRule_LooseAdrenalin = 14,
        kNum_Rules = 15
    };
    // ruleKindTable's values: the choices a rule offers (names ours).
    enum {
        kKind_None = 0,
        kKind_OffOn = 1,
        kKind_NoYes = 2,
        kKind_Percent = 3,
        kKind_Seconds = 4,
        kKind_Count = 5,
        kKind_SkillLevel = 6
    };
    enum { kNumRows = 11 };              // rows on the screen; a longer list scrolls

    cFEStateRuleSelect(cUIEngine* engine);
    cFEStateRuleSelect() : cFEState(0) {}
    void setupMenu(signed char first);
    void updateBE(int rule, int value);
    int getBEData(int rule);
    void checkConflictForMenu(cUIListBox* item);
    void updateMenuColor();
    virtual ~cFEStateRuleSelect() {}
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual int onWidgetPair(cUIPair* pPair, unsigned int);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int row);
    virtual void onGainFocus(cUIState*);

    static signed char bigAirRuleList[8] __asm__("cFEStateRuleSelect_bigAirRuleList");
    static signed char raceRuleList[11] __asm__("cFEStateRuleSelect_raceRuleList");
    static signed char rivalPointsRuleList[8] __asm__("cFEStateRuleSelect_rivalPointsRuleList");
    static signed char rivalTimeRuleList[11] __asm__("cFEStateRuleSelect_rivalTimeRuleList");
    static signed char slopestyleRuleList[10] __asm__("cFEStateRuleSelect_slopestyleRuleList");
    static signed char superpipeRuleList[8] __asm__("cFEStateRuleSelect_superpipeRuleList");
    static char* ruleHelpTextIDs[] __asm__("cFEStateRuleSelect_ruleHelpTextIDs");
    static char* ruleTextIDs[] __asm__("cFEStateRuleSelect_ruleTextIDs");
    static int ruleCompatMasks[] __asm__("cFEStateRuleSelect_ruleCompatMasks");
    static signed char ruleKindTable[] __asm__("cFEStateRuleSelect_ruleKindTable");
};

CHECK_OFFSET(cFEStateRuleSelect, mpGameEventMapping, 0x048);
CHECK_OFFSET(cFEStateRuleSelect, mCurrentMenuEnableState, 0x04C);
CHECK_OFFSET(cFEStateRuleSelect, mcArraySize, 0x050);
CHECK_OFFSET(cFEStateRuleSelect, mcRuleConflictRefTable, 0x051);
CHECK_OFFSET(cFEStateRuleSelect, mpMenuItemTable, 0x060);
CHECK_SIZE(cFEStateRuleSelect, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$18cFEStateRuleSelect", "cFEStateRuleSelect_vtbl")

// cBraggingRightsMenu: one player's column of the bragging-rights screen: up to eight list boxes, one per rule.

struct cUIMenu;
struct cUIGroup;
struct cUIListBox;

class cBraggingRightsMenu {
public:
    cUIMenu* mpPlayerMenu;          // 0x000
    cUIGroup* mpGroup;              // 0x004
    cUIListBox* mpListBox[8];       // 0x008
    int mbConfirmed;                // 0x028
    int mcItemEnableFlag;           // 0x02C
    cBraggingRightsMenu();
    virtual ~cBraggingRightsMenu() {}

    void setConfirmed(int enabled);
    void setMenuItemColor();
    int findListBoxP(cUIListBox* listBox);
    bool isItemEnable(int itemIndex);
    void setEnableFlag(int flags);
    void setEnableItem(cUIScreen* screen);

    enum { kNotFound = -1 };
    enum { kNumItems = 8 };
};

CHECK_OFFSET(cBraggingRightsMenu, mpPlayerMenu, 0x000);
CHECK_OFFSET(cBraggingRightsMenu, mpGroup, 0x004);
CHECK_OFFSET(cBraggingRightsMenu, mpListBox, 0x008);
CHECK_OFFSET(cBraggingRightsMenu, mbConfirmed, 0x028);
CHECK_OFFSET(cBraggingRightsMenu, mcItemEnableFlag, 0x02C);
CHECK_SIZE(cBraggingRightsMenu, 0x34);
RETAIL_VTABLE_ALIAS("_vt$19cBraggingRightsMenu", "cBraggingRightsMenu_vtbl")

// One bragging-rights rule: what a player gives the opponent or takes on (EA's names).
enum eBRAGRIGHTs {
    kBRAGRIGHTS_GIVEHEADSTART = 0, kBRAGRIGHTS_GIVEFULLBOOST = 1, kBRAGRIGHTS_GIVEFASTRECOVERY = 2,
    kBRAGRIGHTS_TAKENOUBER = 3, kBRAGRIGHTS_TAKELEAKYAD = 4, kBRAGRIGHTS_TAKELV1CHAR = 5,
    kBRAGRIGHTS_TAKEHALFPOINTS = 6, kBRAGRIGHTS_STARTINHOLE = 7, kBRAGRIGHTS_NUM = 8
};

// cFEStateBraggingRights: the handicaps two players agree on before a race, online or side by side: two columns of
// rules, each to be confirmed by its player.

struct cFEStateNetHelpPopup;

struct cFEStateBraggingRights : public cFEStateNet {
    cBraggingRightsMenu mMenuCtrl[2]; // 0x6D0
    signed char* mpGameEventMapping; // 0x738

    // A row without a rule in mpGameEventMapping (names ours).
    enum { kNoRule = -1 };
    // The miMiscData of the "cancel challenge" popup (names ours).
    enum { kCancelChallengePopup = 2104 };

    cFEStateBraggingRights(cUIEngine* engine);
    cFEStateBraggingRights();
    void updateBE(int player, int rule, int value);
    void updateConfirmedState();
    virtual ~cFEStateBraggingRights() {}
    virtual void onCreateScreen();
    virtual void onUpdate();
    int getBEData(int player, int rule);
    virtual void onMenuGainFocus(cUIGroup*) {}
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void onCancelChallengePopupEvent(cUIState* popup, int event);
    virtual void onRender2D();
    virtual int handleEvent(int eventType, void* eventData);
    virtual bool onGainTransition(bool);
    virtual void onGainFocus(cUIState* pPrevState);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual int onNetEvent(int eventType, void* eventData);

    static char* ruleTextIdTable[] __asm__("cFEStateBraggingRights_ruleTextIdTable");
    static signed char bigAirRuleList[7] __asm__("cFEStateBraggingRights_bigAirRuleList");
    static signed char raceRuleList[6] __asm__("cFEStateBraggingRights_raceRuleList");
    static signed char rivalPointsRuleList[7] __asm__("cFEStateBraggingRights_rivalPointsRuleList");
    static signed char rivalTimeRuleList[5] __asm__("cFEStateBraggingRights_rivalTimeRuleList");
    static signed char slopestyleRuleList[7] __asm__("cFEStateBraggingRights_slopestyleRuleList");
    static signed char superpipeRuleList[7] __asm__("cFEStateBraggingRights_superpipeRuleList");
};

CHECK_OFFSET(cFEStateBraggingRights, mMenuCtrl, 0x6D0);
CHECK_OFFSET(cFEStateBraggingRights, mpGameEventMapping, 0x738);
CHECK_SIZE(cFEStateBraggingRights, 0x73C);
RETAIL_VTABLE_ALIAS("_vt$22cFEStateBraggingRights", "cFEStateBraggingRights_vtbl")

#endif /* FE_FESTATERULESELECT_H */
