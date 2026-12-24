#ifndef FE_OVTEMPLATEDIALOG_H
#define FE_OVTEMPLATEDIALOG_H
#pragma interface

// cOVTemplate_Dialog: the in-game yes/no dialog template (quit, restart, give up ...), and cOVState_QUIT, the quit
// dialog built on it. Retail code in the decomp's unit fe/ovtemplatedialog.cpp, constructors/destructors in
// fe/all_in_one_fe.cpp; EA's source file is not known (the preview's linkonce sections name _$_13cOVState_QUIT,
// _$_22cOVState_QUITCHALLENGE, _$_24cOVState_QUITCOMPETITION).
//
// cOVTemplate_Dialog: vtable cOVTemplate_Dialog_vtbl; constructor cOVTemplate_Dialog_cOVTemplate_Dialog (out of
// line, no callers), destructor cOVTemplate_Dialog__cOVTemplate_Dialog. On Tour size 0x94 = 0x90 + mDialogType. Its
// methods are cOVTemplate_Dialog_onCreateScreen / onWidgetCreate / onWidgetEvent / onWidgetMenu / onUpdate.
//
// The dialog overlays add no members: each is cMemMan_alloc(0xA0, "cOVStateOverlay") with its own vtable (all
// slots but the destructor are the template's, except cOVState_QUIT's onUpdate) and mDialogType set by the
// factory (cOVStateManager_triggerOverlay / triggerPopup):
//   id 23 kind 0 cOVState_RESTART_vtbl            "kT_OVRCMNRestartEvent"
//   id 24 kind 1 cOVState_QUIT_vtbl               "kT_OVRCMNQuitGame" (constructor cOVState_QUIT_cOVState_QUIT, own
//                                                 method cOVState_QUIT_onUpdate)
//   id 25 kind 2 cOVState_RESTARTCHALLENGE_vtbl   "kT_OVRCMNRestartChal"
//   id 26 kind 3 cOVState_QUITCHALLENGE_vtbl      "kT_OVRCMNQuitChal"
//   id 27 kind 4 cOVState_QUITCOMPETITION_vtbl    "kT_CMNQuitEventQues"
//   id 28 kind 5 cOVState_GIVEUP_vtbl             "kT_CMNGiveUp"
//   id 38 kind 6 cOVState_SAVEPROMPT_vtbl         "kT_CMNSaveBeforeQuit"
// The class names: each vtable's slot 1 is the destructor of that name (cOVState_RESTART__cOVState_RESTART ...; the
// preview's linkonce sections name _$_13cOVState_QUIT, _$_22cOVState_QUITCHALLENGE, _$_24cOVState_QUITCOMPETITION),
// in On Tour's tOVStateEnum order (RESTART, QUIT, RESTARTCHALLENGE, QUITCHALLENGE, QUITCOMPETITION, GIVEUP; SAVEPROMPT
// after AUTOSAVE, retail id 37), and each kind's title text above (onCreateScreen) fits its name. On Tour's
// QUITCHALLENGE / QUITCOMPETITION / RESTART / RESTARTCHALLENGE / GIVEUP / SAVEPROMPT are all 0x94 = the
// template's size. So cOVState_QUIT_onUpdate and the template's methods take a cOVTemplate_Dialog*.
//
// Derives from cOVState (fe/ovstate.h, 0x9C); its own members at their retail offsets. Evidence tags:
//   [R] retail's constructors (the cOVState part is inlined: mOVID, mDoneTransition, mAllowPauseMenu, mRemovePDA,
//       mszChatBuff, vptr), destructors and the cMemMan_alloc(size, "cOVStateOverlay") sizes in
//       cOVStateManager_triggerOverlay / cOVStateManager_triggerPopup (fe/ovtemplatedialog.cpp);
//   [P] the July 2003 preview's inline accessors (inherited cUIState/cOVState fields only; see ui/uistate.h);
//   [U] how retail code uses the field (C in src/fe/ovtemplatedialog.cpp, and the asm);
//   [O] SSX On Tour's DWARF (builds/x/ontour_kor/dwarf/types.h): member names and order. On Tour's cOVState is
//       0x90 (retail 0x9C) and its bools are 1 byte (retail's are words), so its offsets are not used.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/ovstate.h"

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;

struct cOVTemplate_Dialog : public cOVState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cOVTemplate_Dialog_vtbl or a dialog overlay's vtable, stored after cOVState_vtbl by the constructors
    // cOVTemplate_Dialog's notes on cUIState's fields:
    //   mpEngine: [U] cUIEngine_addScreenByHashName(mpEngine, ...)
    //   mpScreen: [U] onCreateScreen stores the dialog screen; widget lookups go through it
    // cOVState (fe/ovstate.h, 0x9C)
    // cOVTemplate_Dialog's notes on cOVState's fields:
    //   mRemovePDA: [U] onWidgetEvent sets it
    // --- cOVTemplate_Dialog (On Tour: size 0x94)
    int mDialogType;                // 0x09C [O]; [R] the factory and cOVState_QUIT_cOVState_QUIT store the dialog kind (0-6, see
                                    //       above); [U] onCreateScreen / onWidgetCreate / onWidgetEvent switch on it

    // The dialog kinds (mDialogType; names ours, after the overlay that stores each): [R]
    // cOVStateManager_triggerOverlay gives kOVSTATE_RESTART 0, kOVSTATE_QUIT 1, kOVSTATE_RESTARTCHALLENGE 2,
    // kOVSTATE_QUITCHALLENGE 3, kOVSTATE_QUITCOMPETITION 4, kOVSTATE_GIVEUP 5 and kOVSTATE_SAVEPROMPT 6; [U]
    // onCreateScreen titles them kT_OVRCMNRestartEvent, kT_OVRCMNQuitGame, kT_OVRCMNRestartChal, kT_OVRCMNQuitChal,
    // kT_CMNQuitEventQues, kT_CMNGiveUp and kT_CMNSaveBeforeQuit.
    enum {
        kDialogRestart = 0, kDialogQuit = 1, kDialogRestartChallenge = 2, kDialogQuitChallenge = 3,
        kDialogQuitCompetition = 4, kDialogGiveUp = 5, kDialogSavePrompt = 6
    };

    // inline: retail's cOVState_QUIT constructor and cOVStateManager_triggerOverlay inline it; its out-of-line copy
    // cOVTemplate_Dialog_cOVTemplate_Dialog stays a C function
    cOVTemplate_Dialog(cUIEngine* engine, tOVStateEnum overlayId) : cOVState(engine, overlayId) {}

    // Methods bound to their retail symbols by asm labels.
    // inline and empty: the seven dialogs' destructors inline it; retail's out-of-line copy
    // cOVTemplate_Dialog__cOVTemplate_Dialog stays a C function
    virtual ~cOVTemplate_Dialog() {}
    virtual void onWidgetCreate(cUIThing* item) __asm__("cOVTemplate_Dialog_onWidgetCreate");
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int) __asm__("cOVTemplate_Dialog_onWidgetMenu");
    virtual void onWidgetEvent(cUIThing* w, unsigned int ev) __asm__("cOVTemplate_Dialog_onWidgetEvent");
    virtual void onCreateScreen() __asm__("cOVTemplate_Dialog_onCreateScreen");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onUpdate() __asm__("cOVTemplate_Dialog_onUpdate");
};

CHECK_OFFSET(cOVTemplate_Dialog, mDialogType, 0x9C);
CHECK_SIZE(cOVTemplate_Dialog, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$18cOVTemplate_Dialog", "cOVTemplate_Dialog_vtbl")

// cOVState_QUIT: the quit dialog (overlay id 24, dialog kind 1; table above). No members of its own (the template's
// 0xA0); its only own slot is onUpdate. Constructor and destructor in fe/all_in_one_fe.cpp.
struct cOVState_QUIT : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_QUIT_vtbl (0x004748F8)
    cOVState_QUIT(cUIEngine* engine, tOVStateEnum overlayId) __asm__("cOVState_QUIT_cOVState_QUIT");
    virtual ~cOVState_QUIT();   // g++'s own symbol _$_13cOVState_QUIT (the retail label renamed)
    virtual void onUpdate() __asm__("cOVState_QUIT_onUpdate");
};

CHECK_SIZE(cOVState_QUIT, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$13cOVState_QUIT", "cOVState_QUIT_vtbl")

// The other six dialogs (overlay ids 23, 25-28 and 38; dialog kinds in the table above): no members and no slots of
// their own (cMemMan_alloc(0xA0, "cOVStateOverlay")); only their destructors are out of line (fe/all_in_one_fe.cpp).
// [R] cOVStateManager_triggerOverlay builds each inline: the template's constructor, then the dialog kind.

struct cOVState_RESTART : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_RESTART_vtbl (0x004749D0), overlay id 23: the restart-event dialog
    cOVState_RESTART(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Dialog(engine, overlayId)
    {
        mDialogType = kDialogRestart;
    }
    virtual ~cOVState_RESTART();   // g++'s own symbol _$_16cOVState_RESTART (the retail label renamed)
};

CHECK_SIZE(cOVState_RESTART, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$16cOVState_RESTART", "cOVState_RESTART_vtbl")

struct cOVState_RESTARTCHALLENGE : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_RESTARTCHALLENGE_vtbl (0x00474820), overlay id 25: the restart-challenge dialog
    cOVState_RESTARTCHALLENGE(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Dialog(engine, overlayId)
    {
        mDialogType = kDialogRestartChallenge;
    }
    // g++'s own symbol _$_25cOVState_RESTARTCHALLENGE (the retail label renamed)
    virtual ~cOVState_RESTARTCHALLENGE();
};

CHECK_SIZE(cOVState_RESTARTCHALLENGE, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$25cOVState_RESTARTCHALLENGE", "cOVState_RESTARTCHALLENGE_vtbl")

struct cOVState_QUITCHALLENGE : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_QUITCHALLENGE_vtbl (0x00474748), overlay id 26: the quit-challenge dialog
    cOVState_QUITCHALLENGE(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Dialog(engine, overlayId)
    {
        mDialogType = kDialogQuitChallenge;
    }
    virtual ~cOVState_QUITCHALLENGE();   // g++'s own symbol _$_22cOVState_QUITCHALLENGE (the retail label renamed)
};

CHECK_SIZE(cOVState_QUITCHALLENGE, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$22cOVState_QUITCHALLENGE", "cOVState_QUITCHALLENGE_vtbl")

struct cOVState_QUITCOMPETITION : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_QUITCOMPETITION_vtbl (0x00474670), overlay id 27: the quit-competition dialog
    cOVState_QUITCOMPETITION(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Dialog(engine, overlayId)
    {
        mDialogType = kDialogQuitCompetition;
    }
    virtual ~cOVState_QUITCOMPETITION();   // g++'s own symbol _$_24cOVState_QUITCOMPETITION (the retail label renamed)
};

CHECK_SIZE(cOVState_QUITCOMPETITION, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$24cOVState_QUITCOMPETITION", "cOVState_QUITCOMPETITION_vtbl")

struct cOVState_GIVEUP : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_GIVEUP_vtbl (0x00474598), overlay id 28: the give-up dialog
    cOVState_GIVEUP(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Dialog(engine, overlayId)
    {
        mDialogType = kDialogGiveUp;
    }
    virtual ~cOVState_GIVEUP();   // g++'s own symbol _$_15cOVState_GIVEUP (the retail label renamed)
};

CHECK_SIZE(cOVState_GIVEUP, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$15cOVState_GIVEUP", "cOVState_GIVEUP_vtbl")

struct cOVState_SAVEPROMPT : public cOVTemplate_Dialog {
    // the vptr: [R] cOVState_SAVEPROMPT_vtbl (0x004744C0), overlay id 38: the save-before-quit dialog
    cOVState_SAVEPROMPT(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Dialog(engine, overlayId)
    {
        mDialogType = kDialogSavePrompt;
    }
    virtual ~cOVState_SAVEPROMPT();   // g++'s own symbol _$_19cOVState_SAVEPROMPT (the retail label renamed)
};

CHECK_SIZE(cOVState_SAVEPROMPT, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$19cOVState_SAVEPROMPT", "cOVState_SAVEPROMPT_vtbl")


// ---------------------------------------------------------------------------------------------------------------------
// cPDATemplate: the in-game PDA frame (screens "PDATemplate" and "bganim1", with the "temperature" text), kept by the
// overlay manager in cOVStateManager_mpPDATemplate (cOVStateManager_addPDATemplate pushes it as an explicit state,
// cOVStateManager_removePDATemplate takes it down). A plain cUIState, not a cOVState.
// EA's source file is not known. Retail code: onCreateScreen in fe/ovtemplatedialog (0x0020A778); the dtor
// cPDATemplate__cPDATemplate and the ctor cPDATemplate_cPDATemplate in fe/all_in_one_fe (0x0021CA88, 0x0021CAA8).
//
// Size 0x48: [R] cMemMan_alloc(0x48, "PDATemplate") + cUIState_cUIState(mem, pEngine) + vtable in
// cOVStateManager_addPDATemplate; [O] On Tour's class is 0x48 (no members).
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cPDATemplate_vtbl (0x004743F0, 24 slots:
// 1 dtor, 4 onCreateScreen; the rest cUIState's). The dtor only runs cUIState__cUIState (its C definition declares no
// parameters: this stays in a0).
// Derives from cUIState (ui/uistate.h). Evidence tags: [R] retail's ctor / dtor / allocation; [U] how retail code uses
// the field; [O] SSX On Tour's DWARF (class cPDATemplate, cUIState): names, types and order.

struct cPDATemplate : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cPDATemplate_vtbl (ctor, cOVStateManager_addPDATemplate)
    // cPDATemplate's notes on cUIState's fields:
    //   mHashName: [U] onCreateScreen stores 41
    //   mpEngine: [U] onCreateScreen adds "PDATemplate" and "bganim1" through it
    //   mpScreen: [U] onCreateScreen stores the "PDATemplate" screen and looks "temperature" up on it

    // Methods bound to their retail symbols by asm labels.
    cPDATemplate(cUIEngine* engine) __asm__("cPDATemplate_cPDATemplate");
    // retail's destructor cPDATemplate__cPDATemplate stays a C function: it stores no vptr (an implicit destructor's
    // codegen), and g++ 2.95's `cPDATemplate::~cPDATemplate() {}` stores cPDATemplate_vtbl first; declared first, it
    // keeps the vtable out of the units defining the overrides
    virtual ~cPDATemplate();
    virtual void onCreateScreen() __asm__("cPDATemplate_onCreateScreen");
};

CHECK_SIZE(cPDATemplate, 0x48);
RETAIL_VTABLE_ALIAS("_vt$12cPDATemplate", "cPDATemplate_vtbl")


// ---------------------------------------------------------------------------------------------------------------------
// cOVTemplate_Simple: the simple one-option overlay template: cOVState's screen plus an "overlayMenu" with one visible
// option ("overlayOpt0", the localised name of cOVState_overlayOptionTextIDs[cOVTemplate_Simple_optionLabelTable[0]]); picking it (event 5) sets
// cOVStateManager_mStatus to 1. Its onCreateScreen / onWidgetMenu / onWidgetEvent fill the slots of the overlay vtables
// built on it (cOVState_MULTI_PREEVENT_vtbl, cOVState_FREESTYLE_PREEVENT_vtbl, cOVState_HEAT_PREEVENT_vtbl cOVState_HEAT_PREEVENT, ...; those classes have their own headers).
// (There is no class "cOVTemplate": the cOVTemplate_* prefix covers cOVTemplate_Simple, cOVTemplate_Dialog (above) and
// cOVTemplate_PauseMenu (fe/ovstatepause.h).)
// EA's source file is not known. Retail code: onCreateScreen / onWidgetMenu / onWidgetEvent in fe/ovtemplatedialog
// (0x0020D1D8 ... 0x0020D318); the dtor and the (pEngine, id) ctor in fe/all_in_one_fe (0x0021C708, 0x0021C730).
//
// Size 0x9C: [O] On Tour's class is 0x90 = On Tour's cOVState (no members of its own); retail's cOVState is 0x9C
// (fe/ovstate.h) and the ctor writes nothing past mOVID (0x98). Retail never calls the out-of-line ctor.
// Base: cOVState (fe/ovstate.h, 0x9C) : cUIState : cListNode (vptr at 0x8). The ctor runs cUIState_cUIState, the
// inlined cOVState ctor (mOVID, the three bools, cOVState_vtbl, mszChatBuff = " "), then stores cOVTemplate_Simple_vtbl
// (cOVTemplate_Simple_vtbl, 25 slots: 1 dtor, 4 onCreateScreen, 19 onWidgetEvent, 20 onWidgetMenu, 25 cOVState_allowPauseMenu); the
// dtor stores cOVState_vtbl and runs cUIState__cUIState.
// Derives from cOVState (fe/ovstate.h); its own members at their retail offsets. fe/ovstate.h has the inherited fields'
// full evidence. Evidence tags: [R] retail's ctors / dtor; [P] the July 2003 preview (fe/ovstate.h); [U] how retail
// code uses the field; [O] SSX On Tour's DWARF (builds/x/ontour_kor/dwarf/types.h): names, types and order.

struct cOVTemplate_Simple : public cOVState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cOVTemplate_Simple_vtbl cOVTemplate_Simple_vtbl (ctor), cOVState_vtbl (dtor)
    // cOVTemplate_Simple's notes on cUIState's fields:
    //   mpScreen: [U] onCreateScreen looks "overlayMenu" and "overlayOpt0" ... "overlayOpt4" up on it
    // cOVState (fe/ovstate.h, 0x9C)

    // Methods bound to their retail symbols by asm labels.
#if !RETAIL_VTABLES
    // Host build: the constructor retail has only as its out-of-line copy cOVTemplate_Simple_cOVTemplate_Simple.
    cOVTemplate_Simple(cUIEngine* engine, tOVStateEnum overlayId) : cOVState(engine, overlayId) {}
#endif
    virtual ~cOVTemplate_Simple();   // g++'s own symbol _$_18cOVTemplate_Simple (the retail label renamed)
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
        __asm__("cOVTemplate_Simple_onWidgetMenu");
    virtual void onWidgetEvent(cUIThing* widget, unsigned int key) __asm__("cOVTemplate_Simple_onWidgetEvent");
    virtual void onCreateScreen() __asm__("cOVTemplate_Simple_onCreateScreen");

    static int optionLabelTable[2] __asm__("cOVTemplate_Simple_optionLabelTable");
};

CHECK_SIZE(cOVTemplate_Simple, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$18cOVTemplate_Simple", "cOVTemplate_Simple_vtbl")

extern char cOVState_GIVEUP_vtbl[];
extern char cOVState_QUIT_vtbl[];
extern char cOVState_QUITCHALLENGE_vtbl[];
extern char cOVState_QUITCOMPETITION_vtbl[];
extern char cOVState_RESTART_vtbl[];
extern char cOVState_RESTARTCHALLENGE_vtbl[];
extern char cOVState_SAVEPROMPT_vtbl[];
extern char cOVTemplate_Dialog_vtbl[];
extern char cOVTemplate_Simple_vtbl[];
extern char cPDATemplate_vtbl[];

#endif /* FE_OVTEMPLATEDIALOG_H */
