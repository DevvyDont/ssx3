#ifndef FE_FESTATENETCHALLENGE_H
#define FE_FESTATENETCHALLENGE_H
#pragma interface

// The challenge popups, which cFEStateNet::challengePlayer pushes.
//
// cFEStateChallengePopup: sets up the race of a challenge (ranked, CPU riders, icons, event) and sends it.
//
// cFEStateChallengeReceivedPopup: shows a challenge and the challenger's record, to accept or decline.
//
// docs/classes/festatenetchallenge.md has the evidence for the layouts and the names.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "bx/bxstring.h"

struct cUIListBox;

struct cBENewRaceInterface;
struct cUIScreen;
struct cUIText;

// Which options a challenge may change in one kind of event.
struct tChallengeOptions {
    int mCPURiders;
    int mPowerUps;
    int mPointIcons;
    int mMultipliers;
};

struct cFEStateChallengePopup : public cFEStateNet {
    int mbChallengeSent;            // 0x6D0
    int mbFirstCreate;              // 0x6D4
    tChallengeOptions* mpEventOptions; // 0x6D8
    cUIListBox* mpLBRankedGame;     // 0x6DC
    cUIListBox* mpLBCPURiders;      // 0x6E0
    cUIListBox* mpLBPowerUps;       // 0x6E4
    cUIListBox* mpLBMultipliers;    // 0x6E8
    cUIListBox* mpLBPointIcons;     // 0x6EC

    cFEStateChallengePopup(cUIEngine* engine, cUIState* owner);
    cFEStateChallengePopup() : cFEStateNet(0, 0)
    {
        mpEventOptions = &defaultEventOptions;
        mbChallengeSent = 0;
    }
    virtual ~cFEStateChallengePopup()
    {
        cFEStateNet* parent = (cFEStateNet*)mpParentState;
        parent->publishPresence();
    }
    virtual void onPopupEvent(cUIState*pPopup, unsigned int Event);
    virtual void onCreateScreen();
    virtual bool onLoseTransition() { return true; }
    virtual bool onGainTransition(bool);
    virtual void onUpdate();
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void applyRaceOptions();
    void setOptionsLocked(int locked);
    void setOptionListBoxes(int ranked);
    void showListBoxArrows(cUIText* item, int on);
    virtual void onErrorPopupEvent(cUIState* popup, int event);                   // 33 (its own virtual)
    int onNetEvent(int msgId, void* data);
    void clearChallengeSent();
    void fillRaceTexts(cBENewRaceInterface* race, cUIScreen* screen);
    virtual void onGainFocus(cUIState* pPrevState);
    void setChallengeSent();
    // Overrides of base-class virtuals.
    virtual void publishPresence();

    static tChallengeOptions bigAirEventOptions __asm__("cFEStateChallengePopup_bigAirEventOptions");
    static tChallengeOptions rivalPointsEventOptions __asm__("cFEStateChallengePopup_rivalPointsEventOptions");
    static tChallengeOptions rivalTimeEventOptions __asm__("cFEStateChallengePopup_rivalTimeEventOptions");
    static tChallengeOptions slopestyleEventOptions __asm__("cFEStateChallengePopup_slopestyleEventOptions");
    static tChallengeOptions superpipeEventOptions __asm__("cFEStateChallengePopup_superpipeEventOptions");
    static tChallengeOptions defaultEventOptions __asm__("cFEStateChallengePopup_defaultEventOptions");
    // [1]: the CPU riders last chosen; [0] is only cleared.
    static int raceSetup[2] __asm__("cFEStateChallengePopup_raceSetup");
};

CHECK_OFFSET(cFEStateChallengePopup, mbChallengeSent, 0x6D0);
CHECK_OFFSET(cFEStateChallengePopup, mbFirstCreate, 0x6D4);
CHECK_OFFSET(cFEStateChallengePopup, mpEventOptions, 0x6D8);
CHECK_OFFSET(cFEStateChallengePopup, mpLBRankedGame, 0x6DC);
CHECK_OFFSET(cFEStateChallengePopup, mpLBCPURiders, 0x6E0);
CHECK_OFFSET(cFEStateChallengePopup, mpLBPowerUps, 0x6E4);
CHECK_OFFSET(cFEStateChallengePopup, mpLBMultipliers, 0x6E8);
CHECK_OFFSET(cFEStateChallengePopup, mpLBPointIcons, 0x6EC);
CHECK_SIZE(cFEStateChallengePopup, 0x6F0);
RETAIL_VTABLE_ALIAS("_vt$22cFEStateChallengePopup", "cFEStateChallengePopup_vtbl")

struct cUIScreen;

struct cFEStateChallengeReceivedPopup : public cFEStateNet {
    cBXString mszChallenger;        // 0x6D0
    int mbAccepted;                 // 0x6D4

    cFEStateChallengeReceivedPopup(cUIEngine* pEngine, cFEStateNet* pParentState, const char* name)
        __asm__("__30cFEStateChallengeReceivedPopupP9cUIEngineP11cFEStateNetPCc");
    cFEStateChallengeReceivedPopup() : cFEStateNet(0, 0) {}
    virtual ~cFEStateChallengeReceivedPopup()
    {
        cFEStateNet* parent = (cFEStateNet*)mpParentState;
        parent->publishPresence();
    }
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* obj);
    virtual bool onLoseTransition() { return true; }
    virtual void onUpdate();
    virtual void onWidgetEvent(cUIThing* obj, unsigned int msg);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    void publishPresence();
    virtual void onErrorPopupEvent(cUIState* popup, int event);           // 33 (its own virtual)
    int onNetEvent(int msgId, void* data);
    void fillRaceTexts(cBENewRaceInterface* race, cUIScreen* screen);
    void setAccepted();
    void clearAccepted();
    void declineChallenge();
};

CHECK_OFFSET(cFEStateChallengeReceivedPopup, mszChallenger, 0x6D0);
CHECK_OFFSET(cFEStateChallengeReceivedPopup, mbAccepted, 0x6D4);
CHECK_SIZE(cFEStateChallengeReceivedPopup, 0x6D8);
RETAIL_VTABLE_ALIAS("_vt$30cFEStateChallengeReceivedPopup", "cFEStateChallengeReceivedPopup_vtbl")

#endif /* FE_FESTATENETCHALLENGE_H */
