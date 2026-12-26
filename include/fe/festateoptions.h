#ifndef FE_FESTATEOPTIONS_H
#define FE_FESTATEOPTIONS_H
#pragma interface

// fe/festateoptions.cpp: the front end's options menu and the screens it opens. The evidence for sizes, offsets and
// names is in docs/classes/festateoptions.md; the game, sound and HUD screens have headers of their own.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/fememcard.h"
#include "fe/festate.h"
#include "fe/ovstate.h"

// The controller screen ("22control"): vibration on or off and the default or the pro button layout, for each pad.
struct cFEStateOptionsController : public cFEState {
    int mTimer[2];          // 0x048 frames left of each pad's test buzz, which starts when vibration is switched on
    char mVibrateOn;        // 0x050 bit 0 / bit 1 = pad 0 / pad 1 is buzzing
    char unk_051[0x3];      // 0x051 padding

    enum { kTestVibrationFrames = 60 };   // (name ours)

    cFEStateOptionsController() : cFEState(0) { mVibrateOn = 0; }
    cFEStateOptionsController(cUIEngine* engine);
    void updateWidget();
    void displayPadConfig(int isDefault);
    void vibratePad(int idx, float x, float y);
    virtual ~cFEStateOptionsController() {}
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual void onUpdate();
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int);
    virtual int onWidgetPair(cUIPair* pair, unsigned int event);
    virtual void onDestroyScreen();
    virtual void onLoseFocus(cUIState*);

    static char* defaultPadPicName __asm__("cFEStateOptionsController_defaultPadPicName");
    static char* proPadPicName __asm__("cFEStateOptionsController_proPadPicName");
};

CHECK_OFFSET(cFEStateOptionsController, mTimer, 0x048);
CHECK_OFFSET(cFEStateOptionsController, mVibrateOn, 0x050);
CHECK_OFFSET(cFEStateOptionsController, unk_051, 0x051);
CHECK_SIZE(cFEStateOptionsController, 0x54);
RETAIL_VTABLE_ALIAS("_vt$25cFEStateOptionsController", "cFEStateOptionsController_vtbl")

struct cKeyboardPopup;
struct cFEPopupConfirm;

// The memory card screen for saving or loading the options and the profile; the online menus use it too.
struct cFEStateOptionsDeviceSelect : public cFEMemCard {
    int mIsSaveScreen;      // 0x22C save, else load
    int mbOnline;           // 0x230 opened from the online menus: another screen follows
    int mIsHidden;          // 0x234 the action buttons are hidden
    int mbChoseToSave;      // 0x238 a slot was picked; cleared by going back

    cFEStateOptionsDeviceSelect() : cFEMemCard(0, 0) {}
    cFEStateOptionsDeviceSelect(cUIEngine* engine, int cardMode, int isSave, int isOnline);

    virtual ~cFEStateOptionsDeviceSelect() {}
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual void hideActionButtons(bool hide);
    virtual void updateDone();
    virtual void displayStatus();
    virtual int onWidgetMenu(cUIMenu* widget, unsigned int msg, unsigned int);
    virtual void hideDeleteButton(bool hide);
    virtual void hideMainButton(bool hideLoad, bool hideSave);
};

CHECK_OFFSET(cFEStateOptionsDeviceSelect, mIsSaveScreen, 0x22C);
CHECK_OFFSET(cFEStateOptionsDeviceSelect, mbOnline, 0x230);
CHECK_OFFSET(cFEStateOptionsDeviceSelect, mIsHidden, 0x234);
CHECK_OFFSET(cFEStateOptionsDeviceSelect, mbChoseToSave, 0x238);
CHECK_SIZE(cFEStateOptionsDeviceSelect, 0x23C);
RETAIL_VTABLE_ALIAS("_vt$27cFEStateOptionsDeviceSelect", "cFEStateOptionsDeviceSelect_vtbl")

// The options menu ("18options"). Its rows are the widgets "1" to "8"; row 6 opens the keyboard for cheat codes.
// Leaving with something changed asks first whether to save the options.
struct cFEStateOptions : public cFEState {
    int mbToSaveOptionScreen;       // 0x048 the player wants to save: the save screen comes next
    int mbLetFrameGo;               // 0x04C 0 while the question is up: the menu takes no keys
    cKeyboardPopup* mpKeyboard;     // 0x050 for the cheat code

    cFEStateOptions() : cFEState(0) {}
    cFEStateOptions(cUIEngine* engine, int reset);
    void saveOptionPrompt();
    virtual ~cFEStateOptions() {}
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* item);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual bool onInputBegin(cUIInput* pInput);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int index);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);

    // Set by the four option screens when something was changed there.
    static int controllerChangedFlag __asm__("cFEStateOptions_controllerChangedFlag");
    static int gameChangedFlag __asm__("cFEStateOptions_gameChangedFlag");
    static int hudChangedFlag __asm__("cFEStateOptions_hudChangedFlag");
    static int savePromptShownFlag __asm__("cFEStateOptions_savePromptShownFlag");
    static int soundChangedFlag __asm__("cFEStateOptions_soundChangedFlag");
};

CHECK_OFFSET(cFEStateOptions, mbToSaveOptionScreen, 0x048);
CHECK_OFFSET(cFEStateOptions, mbLetFrameGo, 0x04C);
CHECK_OFFSET(cFEStateOptions, mpKeyboard, 0x050);
CHECK_SIZE(cFEStateOptions, 0x54);
RETAIL_VTABLE_ALIAS("_vt$15cFEStateOptions", "cFEStateOptions_vtbl")

// The save/load menu ("25saveload"): save options, load options, load a replay, and "new game", which asks first and
// then resets the profile and both front-end riders.
struct cFEStateOptionsSaveLoad : public cFEState {
    signed char mSaveLoadCurrentCtrl;   // 0x048 the pad that chose "new game" (On Tour: mCurrentCtrl, as the base's)
    char unk_049[0x3];                  // 0x049 padding

    // What a row does (names ours): the first three are what cFECustom::getNextState takes for this state.
    enum { kSaveOptions = 0, kLoadReplay = 1, kLoadOptions = 2, kNewGame = 3 };

    cFEStateOptionsSaveLoad() : cFEState(0) {}
    cFEStateOptionsSaveLoad(cUIEngine* engine);
    virtual ~cFEStateOptionsSaveLoad() {}
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* widget);
    virtual void onPreRender2D();
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
};

CHECK_OFFSET(cFEStateOptionsSaveLoad, mSaveLoadCurrentCtrl, 0x048);
CHECK_OFFSET(cFEStateOptionsSaveLoad, unk_049, 0x049);
CHECK_SIZE(cFEStateOptionsSaveLoad, 0x4C);
RETAIL_VTABLE_ALIAS("_vt$23cFEStateOptionsSaveLoad", "cFEStateOptionsSaveLoad_vtbl")

extern "C" bool applyCheatCode(char* code);

#endif /* FE_FESTATEOPTIONS_H */
