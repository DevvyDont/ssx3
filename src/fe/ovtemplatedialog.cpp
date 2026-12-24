#include "vtable.h"
#include "pc_hook.h"
#include "common.h"
#include "be/beintmission.h"
#include "be/beintscore.h"
#include "ui/uitext.h"
#include "fe/ovstate.h"
#include "fe/ovstatemanager.h"
#include "main/gamemode.h"
#include "ui/uiscreen.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "ui/uimenu.h"
#include "replay/replay.h"
#include "be/beintnewrace.h"
#include "fe/ovtemplatedialog.h"
#include "fe/ovstatereplay.h"
#include "fe/ovstatepause.h"
#include "fe/ovstateeventresults.h"
#include "fe/ovstatetransport.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "util/locale.h"
#include "be/be.h"
#include "fe/ovstatebigchallenge.h"
#include "wscript/wscriptman.h"
#include "path/pathstarttype.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/hudradar.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstateheat.h"
#include "fe/ovstatemap.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstates.h"
#include "fe/ovstatetoptimes.h"
#include "libc.h"
#include "main/ssxappdtor.h"
#include "fe/messagecenter.h"
#include "fe/ovstateautosave.h"
#include "fe/ovstateprofile.h"
#include "fe/ovstatesaveoptions.h"
#include "fe/ovstatesavereplay.h"

#ifdef SKIP_ASM
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cUIState_cUIState(void* self, void* mgr);
extern "C" void* cOVState_SAVEREPLAY_cOVState_SAVEREPLAY(void* self, void* mgr, int type);
extern "C" void* cOVState_SAVEOPTIONS_cOVState_SAVEOPTIONS(void* self, void* mgr, int type);
extern "C" void* cOVState_MESSAGECENTER_cOVState_MESSAGECENTER(void* self, void* mgr, int type);
extern "C" void* cOVState_PROFILE_cOVState_PROFILE(void* self, void* mgr, int type, int a3);
extern "C" void* cOVState_AUTOSAVE_cOVState_AUTOSAVE(void* self, void* mgr, int type);
struct sDlgSlot_AB50 {
    int v[2];
    sDlgSlot_AB50() {}
};

inline void* operator new[](unsigned int, void* p) { return p; }

extern unsigned short str_sp_b[];
extern "C" void cOVStateManager_triggerOverlay(int type);
extern void* cWScriptMan_TheWScriptMan;
extern "C" void cGame_exit(void* game, int a);
extern "C" void cOVStateManager_addPDATemplate(void);
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Simple_onCreateScreen);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Builds the screen of a simple overlay: the base overlay screen plus a menu with one visible option.
 *
 * Runs cOVState_onCreateScreen, sets flag 8 in the "overlayMenu" widget's word at +0x90, then walks "overlayOpt0" ...
 * "overlayOpt4" of mpScreen: option 0 gets the localised string named
 * cOVState::overlayOptionTextIDs[cOVTemplate_Simple::optionLabelTable[0]] and that index as its
 * misc data (+0x18); options 1-4 are hidden (setVisible(0), slot 9) and made static (setStatic(1), slot 8). It fills the
 * onCreateScreen slot (+0x24) of cOVTemplate_Simple_vtbl, the vtable that also holds cOVTemplate_Simple_onWidgetMenu and cOVTemplate_Simple_onWidgetEvent; cOVState_FREESTYLE_PREEVENT_onCreateScreen
 * and cOVState_HEAT_PREEVENT_onCreateScreen call it as their base.
 */
void cOVTemplate_Simple::onCreateScreen()
{
    cOVState::onCreateScreen();
    char* list = (char*)mpScreen->getObjectByHashName(GetHashValue32("overlayMenu"));
    *(int*)(list + 0x90) |= 8;
    for (int i = 0; i < 5; i++) {
        char buf[32];
        sprintf(buf, "overlayOpt%d", i);
        cUIThing* optionWidget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (optionWidget != 0) {
            if (i < 1) {
                int labelIndex = cOVTemplate_Simple::optionLabelTable[i];
                ((cUIText*)optionWidget)->setUnicodeStringByID(
                        GetHashValue32(cOVState::overlayOptionTextIDs[labelIndex]));
                optionWidget->mMiscData = labelIndex;
            } else {
                optionWidget->setVisible(0);
                optionWidget->setStatic(1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Simple_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Simple overlay's menu-event filter: kONNEXT gets 0x101, every other event 0.
 *
 * It fills the onWidgetMenu slot (+0xA4) of cOVTemplate_Simple_vtbl and of the overlay vtables built on it (cOVState_MULTI_PREEVENT_vtbl, cOVState_FREESTYLE_PREEVENT_vtbl,
 * cOVState_HEAT_PREEVENT_vtbl).
 *
 * @param menu  the menu (unused)
 * @param event  the menu event
 * @return 0x101 for kONNEXT, else 0
 */
int cOVTemplate_Simple::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Simple_onWidgetEvent);
#ifdef SKIP_ASM
/**
 * Simple overlay's widget handler: selecting a widget (kONNEXT) sets cOVStateManager_mStatus to kOVSTATUS_GOTONEXT, so
 * the next cOVStateManager_update moves on to the next overlay.
 *
 * It fills the onWidgetEvent slot (+0x9C) of cOVTemplate_Simple_vtbl and of the overlay vtables built on it (cOVState_MULTI_PREEVENT_vtbl, cOVState_FREESTYLE_PREEVENT_vtbl,
 * cOVState_HEAT_PREEVENT_vtbl).
 *
 * @param widget  the widget; nothing happens when it is null
 * @param key  the widget event
 */
void cOVTemplate_Simple::onWidgetEvent(cUIThing* widget, unsigned int key)
{
    if (widget != 0 && key == cUIState::kONNEXT) {
        cOVStateManager_mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Dialog_onCreateScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Creates the yes/no dialog overlay ("87yndialog") and sets its question for the dialog kind (+0x9C).
 *
 * Kinds: 0 restart event, 1 quit game, 2 restart challenge, 3 quit challenge, 4 quit event, 5 give up, 6 save
 * before quitting, others quit competition. Kinds 1 and 6 hide the "title_quitchallenge" object.
 */
// Builds the generic dialog overlay: title/body texts depend on the dialog kind at 0x9C.
void cOVTemplate_Dialog::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("87yndialog"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mpScreen->getObjectByHashName(GetHashValue32("yes"))->mMiscData = 0;
    mpScreen->getObjectByHashName(GetHashValue32("no"))->mMiscData = 1;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title_quit"));
    switch ((unsigned int)mDialogType) {
    case cOVTemplate_Dialog::kDialogQuit: {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuitGame"));
        cUIThing* quitChallengeTitle = mpScreen->getObjectByHashName(GetHashValue32("title_quitchallenge"));
        quitChallengeTitle->setVisible(0);
        break;
    }
    case cOVTemplate_Dialog::kDialogRestart:
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRestartEvent"));
        break;
    case cOVTemplate_Dialog::kDialogQuitChallenge:
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuitChal"));
        break;
    case cOVTemplate_Dialog::kDialogRestartChallenge:
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRestartChal"));
        break;
    case cOVTemplate_Dialog::kDialogQuitCompetition:
        text->setUnicodeStringByID(GetHashValue32("kT_CMNQuitEventQues"));
        break;
    case cOVTemplate_Dialog::kDialogGiveUp:
        text->setUnicodeStringByID(GetHashValue32("kT_CMNGiveUp"));
        break;
    case cOVTemplate_Dialog::kDialogSavePrompt: {
        text->setUnicodeStringByID(GetHashValue32("kT_CMNSaveBeforeQuit"));
        cUIThing* quitChallengeTitle = mpScreen->getObjectByHashName(GetHashValue32("title_quitchallenge"));
        quitChallengeTitle->setVisible(0);
        break;
    }
    default:
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuitComp"));
        break;
    }
    PC_HOOK(net_end_title, text, mDialogType); // PC: online, End match asks about the match (pc/net/pause.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Dialog_onWidgetCreate);
#ifdef SKIP_ASM
/**
 * Preselects the dialog's "Menu0000" menu when it is created: entry 0 for dialog type 6, entry 1 for every other type.
 *
 * The dialog type is the word at +0x9C, the value cOVStateManager_triggerOverlay stores per dialog overlay (0-6; On
 * Tour mDialogType). It fills the onWidgetCreate slot (+0x94) of the dialog vtables (cOVState_SAVEPROMPT_vtbl ... cOVTemplate_Dialog_vtbl) whose
 * onCreateScreen and onWidgetEvent are cOVTemplate_Dialog_onCreateScreen and cOVTemplate_Dialog_onWidgetEvent.
 *
 * @param item  the widget being created; only the one whose hash name (+0x38) is "Menu0000" is touched
 */
void cOVTemplate_Dialog::onWidgetCreate(cUIThing* item)
{
    int id = item->mHashName;
    if (id == GetHashValue32("Menu0000")) {
        if (mDialogType == cOVTemplate_Dialog::kDialogSavePrompt) {
            ((cUIMenu*)item)->setSelectedByIndex(0);
        } else {
            ((cUIMenu*)item)->setSelectedByIndex(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Dialog_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Dialog's menu-event filter: events 8 and 9 get 0x100, every other event 0x101.
 *
 * It fills the onWidgetMenu slot (+0xA4) of the dialog vtables (cOVState_SAVEPROMPT_vtbl ... cOVTemplate_Dialog_vtbl).
 *
 * @param menu  the menu (unused)
 * @param key  the menu event
 * @return 0x100 for events 8 and 9, else 0x101
 */
int cOVTemplate_Dialog::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Dialog_onWidgetEvent);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct cUIScreen;
extern "C" void cUIStateStack_pop(void* self, int a1);
void cGameModeMan_restorePreviousHeat(void* self) __asm__("cGameModeMan_restorePreviousHeat__FPv");

// Same vtable entry; the void/int return only changes v0/v1 choice around the call.
static inline char* Game_D5A8() { return ((char*)(SSXApp)->Game); }

static inline void Play_20D5A8(char* self)
{
    int f = (*(cUIScreen**)(self + 0x40))->getFrameByLabel(GetHashValue32("TransitionOut"));
    if (f != 0xFFFF) {
        cUIScreen_playFrame(*(void**)(self + 0x40), f, 1);
    }
}

static inline void Pop_20D5A8()
{
    cOVStateManager_mStatus = 3;
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
}

/**
 * Carries out the dialog's answer: Yes restarts, quits or leaves the event by dialog kind; No or back closes
 * it.
 *
 * Yes on kind 0 restarts the event (re-entering it for game events 6-11), 1 quits to the front end, 2 opens
 * overlay 0x1D, 4 switches to free ride at the start point, 5 makes the rider quit the event, 6 opens the
 * save
 * state. No on kind 6 quits without saving. In kind 1 the "Save Profile" branch is dead: its flag is always
 * 0.
 *
 * @param w  the button (its index at +0x18: 0 yes, 1 no), or 0
 * @param ev  widget event number: 5 select, 6 back
 */
void cOVTemplate_Dialog::onWidgetEvent(cUIThing* w, unsigned int ev)
{
    cBE::getBE()->getInterface(0);
    if (((char*)w) == 0) {
        return;
    }
    switch (ev) {
    case 5:
        Play_20D5A8(((char*)this));
        switch (w->mMiscData) {
        case 0:
            mRemovePDA = 1;
            if (PC_HOOK_HANDLED(net_end_yes, mDialogType)) { // PC: online, End match's Yes (pc/net/pause.cpp)
                Pop_20D5A8();
                break;
            }
            switch (mDialogType) {
            case 0: {
                int kind = cBENewRaceInterface_newRace.cGameEvent;
                if (kind >= kGAMEEVENT_TIME_PEAK1 && kind <= kGAMEEVENT_POINTS_PEAK3) {
                    if (cOVStateManager_mIsPauseDialog) {
                        Pop_20D5A8();
                    } else {
                        SSXApp->Game->Replay->stopAutoReplay();
                        cOVStateManager_mStatus = 3;
                    }
                    int location = kLOCATION_ABC1;
                    if (kind == kGAMEEVENT_TIME_PEAK2 || kind == kGAMEEVENT_POINTS_PEAK2) {
                        location = kLOCATION_DBC2;
                    } else if (kind == kGAMEEVENT_TIME_PEAK3 || kind == kGAMEEVENT_POINTS_PEAK3) {
                        location = kLOCATION_EBC3;
                    }
                    cBENewRaceInterface* iface = (cBENewRaceInterface*)SSXApp->BE->getInterface(0);
                    cGameModeMan* gm = SSXApp->GameModeMan;
                    cBE::setState(0);
                    iface->setGameMode(cBENewRaceInterface_newRace.cGameMode);
                    iface->setGameEvent(kind);
                    cBENewRaceInterface::mNextLocation = location;
                    cBENewRaceInterface_newRace.iLocationIdx = location;
                    cBENewRaceInterface::bIsBamLocation = 1;
                    iface->submit();
                    gm->initGameMode(cBENewRaceInterface_newRace.cGameEvent);
                    cGame_exit(SSXApp->Game, 1);
                } else if (cOVStateManager_mIsPauseDialog) {
                    Pop_20D5A8();
                    ((cGame*)Game_D5A8())->restart();
                } else {
                    SSXApp->Game->Replay->stopAutoReplay();
                    cGameModeMan_restorePreviousHeat(SSXApp->GameModeMan);
                    SSXApp->Game->setState(13, 0, 1);
                    cOVStateManager_mStatus = 3;
                }
                break;
            }
            case 1: {
                SSXApp->Game->Replay->stopAutoReplay();
                mRemovePDA = 0;
                cBE::getBE()->getInterface(4);
                if (cGameComm_mGameComm) {
                    cGameComm_mGameComm->localDisconnected(false);
                }
                int any = 0;
                int z = 0;
                SSXApp->BE->getInterface(7);
                cBE::getBE()->getInterface(0);
                if (cBENewRaceInterface_newRace.cGamePath != 0) {
                    cGame_exit(SSXApp->Game, 0);
                } else
                chk:
                if (any) {
                    cUIEngine* ui = SSXApp->Game->UI;
                    cUIState* st = new ("Save Profile", 0x100, 0) cOVState_AUTOSAVE(mpEngine, 1);
                    st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100;
                    ui->mStateStack.pushSpecial(st, false, false);
                } else {
                    cOVStateManager_triggerOverlay(38);
                    cOVStateManager_addPDATemplate();
                }
                // The dead `goto chk` (folded only at combine) keeps `any = 0` from
                // being propagated by gcse, so the zero flag and its test survive
                // as in the original (same trick as gamestate cGFTrackStartState_preloadUpdate).
                { int alwaysOne = z + 1; if (alwaysOne != 1) { any = 1; goto chk; } }
                break;
            }
            case 2:
                cOVStateManager_triggerOverlay(29);
                break;
            case 3:
                Pop_20D5A8();
                ((cWScriptMan*)cWScriptMan_TheWScriptMan)->quitLocalMission();
                break;
            case 4: {
                SSXApp->Game->Replay->stopAutoReplay();
                cOVStateManager_mStatus = 3;
                cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
                cBEMissionInterface* missionIface = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
                cBE::setState(0);
                iface->setGameEvent(0xC);
                iface->setGameMode(4);
                iface->submit();
                SSXApp->GameModeMan->initGameMode(0xC);
                SSXApp->Game->AI->initFreeride();
                missionIface->nextSessionID = 1;
                SSXApp->Game->setState(1, 1, 0);
                SSXApp->Game->partialRestart();
                SSXApp->Game->AI->Players[0]->putAtStartpoint(1, kPATH_START_Session);
                SSXApp->Game->AI->Players[0]->cleanupAfterPutAt(true);
                break;
            }
            case 5:
                Pop_20D5A8();
                SSXApp->Game->AI->Players[0]->quitEvent();
                break;
            case 6: {
                mRemovePDA = 0;
                cUIEngine* ui = SSXApp->Game->UI;
                cUIState* st = new ("Save Profile", 0x100, 0) cOVState_PROFILE(mpEngine, mCurrentCtrl, 0x18);
                st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100;
                ui->mStateStack.pushSpecial(st, false, false);
                break;
            }
            }
            break;
        case 1:
            if (mDialogType != 6) {
                cUIStateStack_pop(&mpEngine->mStateStack, 1);
            } else {
                mRemovePDA = 1;
                cGame_exit(SSXApp->Game, 0);
            }
            break;
        }
        break;
    case 6:
        if (mDialogType != ev) {
            Play_20D5A8(((char*)this));
            cUIStateStack_pop(&mpEngine->mStateStack, 1);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVState_QUIT_onUpdate);
#ifdef SKIP_ASM
struct cUIScreen;

/**
 * Updates the online quit dialog: once the network pause or overlay timer has run out, plays the screen's
 * "TransitionOut" frame and pops the state.
 *
 * After cOVState_onUpdate, when cGameComm_mGameComm exists and its mPauseTimeout or mOverlayTimeout is 0: plays the
 * "TransitionOut" label of mpScreen (cUIScreen_getFrameByLabel, cUIScreen_playFrame) when it exists, and pops one state
 * from mpEngine's state stack (cUIStateStack_pop, On Tour cUIStateStack::pop). It is the onUpdate slot (+0x64) of
 * cOVState_QUIT_vtbl, the dialog type 1 overlay (cOVStateManager_triggerOverlay type 0x18).
 */
void cOVState_QUIT::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        int ok = gameComm->mPauseTimeout == 0 || gameComm->mOverlayTimeout == 0;
        if (ok) {
            int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
            if (frame != cUIScreen::kNoFrame) {
                mpScreen->playFrame(frame, 1);
            }
            mpEngine->mStateStack.pop(1);
        }
    }
}
#endif
