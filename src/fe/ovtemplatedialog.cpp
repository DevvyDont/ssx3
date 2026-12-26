#include "vtable.h"
#include "pc_hook.h"
#include "common.h"
#include "be/beintmission.h"
#include "fe/ovstatemanager.h"
#include "main/gamemode.h"
#include "ui/uiengine.h"
#include "ui/uimenu.h"
#include "replay/replay.h"
#include "be/beintnewrace.h"
#include "fe/ovtemplatedialog.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "be/be.h"
#include "wscript/wscriptman.h"
#include "bx/memnew.h"
#include "libc.h"
#include "fe/ovstateautosave.h"
#include "fe/ovstateprofile.h"

extern cWScriptMan* cWScriptMan_TheWScriptMan;

//100%
INCLUDE_ASM("fe/ovtemplatedialog", onCreateScreen__18cOVTemplate_Simple);
#ifdef SKIP_ASM
// The overlay's menu, with only the first of its options.
void cOVTemplate_Simple::onCreateScreen()
{
    const int kNumOptions = 1;
    cOVState::onCreateScreen();
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("overlayMenu"));
    menu->mAttrMenu.mDisableDirSound = 1;
    for (int i = 0; i < 5; i++) {
        char name[32];
        sprintf(name, "overlayOpt%d", i);
        cUIThing* option = mpScreen->getObjectByHashName(GetHashValue32(name));
        if (option != 0) {
            if (i < kNumOptions) {
                int label = optionLabelTable[i];
                ((cUIText*)option)->setUnicodeStringByID(GetHashValue32(overlayOptionTextIDs[label]));
                option->mMiscData = label;
            } else {
                option->setVisible(false);
                option->setStatic(true);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Simple_onWidgetMenu);
#ifdef SKIP_ASM
int cOVTemplate_Simple::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", cOVTemplate_Simple_onWidgetEvent);
#ifdef SKIP_ASM
void cOVTemplate_Simple::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget != 0 && event == kONNEXT) {
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", onCreateScreen__18cOVTemplate_Dialog);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cOVTemplate_Dialog::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("87yndialog"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mpScreen->getObjectByHashName(GetHashValue32("yes"))->mMiscData = kAnswer_Yes;
    mpScreen->getObjectByHashName(GetHashValue32("no"))->mMiscData = kAnswer_No;
    cUIText* title = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title_quit"));
    switch (mDialogType) {
    case kDialogQuit:
        title->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuitGame"));
        mpScreen->getObjectByHashName(GetHashValue32("title_quitchallenge"))->setVisible(false);
        break;
    case kDialogRestart:
        title->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRestartEvent"));
        break;
    case kDialogQuitChallenge:
        title->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuitChal"));
        break;
    case kDialogRestartChallenge:
        title->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRestartChal"));
        break;
    case kDialogQuitCompetition:
        title->setUnicodeStringByID(GetHashValue32("kT_CMNQuitEventQues"));
        break;
    case kDialogGiveUp:
        title->setUnicodeStringByID(GetHashValue32("kT_CMNGiveUp"));
        break;
    case kDialogSavePrompt:
        title->setUnicodeStringByID(GetHashValue32("kT_CMNSaveBeforeQuit"));
        mpScreen->getObjectByHashName(GetHashValue32("title_quitchallenge"))->setVisible(false);
        break;
    default:
        title->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuitComp"));
        break;
    }
    PC_HOOK(net_end_title, title, mDialogType); // PC: online, End match asks about the match (pc/net/pause.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", onWidgetCreate__18cOVTemplate_DialogP8cUIThing);
#ifdef SKIP_ASM
// The menu starts on No, but on Yes when it asks to save.
void cOVTemplate_Dialog::onWidgetCreate(cUIThing* widget)
{
    int hash = widget->getHashName();
    if (hash == GetHashValue32("Menu0000")) {
        if (mDialogType == kDialogSavePrompt) {
            ((cUIMenu*)widget)->setSelectedByIndex(kAnswer_Yes);
        } else {
            ((cUIMenu*)widget)->setSelectedByIndex(kAnswer_No);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", onWidgetMenu__18cOVTemplate_DialogP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVTemplate_Dialog::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (event <= cUIMenu::kONMISC) {
        if (event < cUIMenu::kONOPTION)
            reply = cUIMenu::kREPLY_DEFAULT;
        else
            return cUIMenu::kREPLY_PLAYEVENT;
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", onWidgetEvent__18cOVTemplate_DialogP8cUIThingUi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
static inline void playTransitionOut(cUIState* state)
{
    int frame = state->mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
    if (frame != cUIScreen::kNoFrame) {
        state->mpScreen->playFrame(frame, 1);
    }
}

// The overlays go and the ride goes on.
static inline void closeOverlays()
{
    cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
    cPauseState::pop();
}

void cOVTemplate_Dialog::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (widget == 0) {
        return;
    }
    switch (event) {
    case kONNEXT:
        playTransitionOut(this);
        switch (widget->mMiscData) {
        case kAnswer_Yes:
            mRemovePDA = 1;
            if (PC_HOOK_HANDLED(net_end_yes, mDialogType)) { // PC: online, End match's Yes (pc/net/pause.cpp)
                closeOverlays();
                break;
            }
            switch (mDialogType) {
            case kDialogRestart: {
                int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
                if (gameEvent >= kGAMEEVENT_TIME_PEAK1 && gameEvent <= kGAMEEVENT_POINTS_PEAK3) {
                    // A peak challenge is three courses: back to the first one's start.
                    if (cOVStateManager::mIsPauseDialog) {
                        closeOverlays();
                    } else {
                        SSXApp->getGame()->getReplay()->stopAutoReplay();
                        cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
                    }
                    int location = kLOCATION_ABC1;
                    if (gameEvent == kGAMEEVENT_TIME_PEAK2 || gameEvent == kGAMEEVENT_POINTS_PEAK2) {
                        location = kLOCATION_DBC2;
                    } else if (gameEvent == kGAMEEVENT_TIME_PEAK3 || gameEvent == kGAMEEVENT_POINTS_PEAK3) {
                        location = kLOCATION_EBC3;
                    }
                    cBENewRaceInterface* newRace = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
                    cGameModeMan* modeMan = SSXApp->getGameManager();
                    cBE::setState(0);
                    newRace->setGameMode(cBENewRaceInterface_newRace.cGameMode);
                    newRace->setGameEvent(gameEvent);
                    cBENewRaceInterface::mNextLocation = location;
                    cBENewRaceInterface_newRace.iLocationIdx = location;
                    cBENewRaceInterface::bIsBamLocation = 1;
                    newRace->submit();
                    modeMan->initGameMode(cBENewRaceInterface_newRace.cGameEvent);
                    SSXApp->getGame()->exit(true);
                } else if (cOVStateManager::mIsPauseDialog) {
                    closeOverlays();
                    SSXApp->getGame()->restart();
                } else {
                    SSXApp->getGame()->getReplay()->stopAutoReplay();
                    SSXApp->getGameManager()->restorePreviousHeat();
                    SSXApp->getGame()->setState(13, 0, 1);
                    cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
                }
                break;
            }
            case kDialogQuit: {
                SSXApp->getGame()->getReplay()->stopAutoReplay();
                mRemovePDA = 0;
                cBE::getBE()->getInterface(kInt_Option);
                if (cGameComm_mGameComm) {
                    cGameComm_mGameComm->localDisconnected(false);
                }
                int bAutosave = 0;      // (never set in retail: the save prompt always comes)
                int zero = 0;
                SSXApp->getBE()->getInterface(kInt_Network);
                cBE::getBE()->getInterface(kInt_Newrace);
                if (cBENewRaceInterface_newRace.cGamePath != 0) {
                    SSXApp->getGame()->exit(false);
                } else
                ask:
                if (bAutosave) {
                    cUIEngine* engine = SSXApp->getGame()->getUI();
                    cUIState* state = new ("Save Profile", 0x100, 0) cOVState_AUTOSAVE(mpEngine, 1);
                    state->mAttrBits.mMode = kPENDINGNEXT;
                    engine->mStateStack.pushSpecial(state, false, false);
                } else {
                    cOVStateManager::triggerOverlay(kOVSTATE_SAVEPROMPT);
                    cOVStateManager::addPDATemplate();
                }
                // Never taken: the jump keeps the compiler from seeing that bAutosave is 0, and its test stays, as in
                // retail.
                { int alwaysOne = zero + 1; if (alwaysOne != 1) { bAutosave = 1; goto ask; } }
                break;
            }
            case kDialogRestartChallenge:
                cOVStateManager::triggerOverlay(kOVSTATE_BIGCHALLENGE_START);
                break;
            case kDialogQuitChallenge:
                closeOverlays();
                cWScriptMan_TheWScriptMan->quitLocalMission();
                break;
            case kDialogQuitCompetition: {
                // On with a free ride from the start of the course.
                SSXApp->getGame()->getReplay()->stopAutoReplay();
                cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
                cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                cBEMissionInterface* mission = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
                cBE::setState(0);
                newRace->setGameEvent(kGAMEEVENT_FREERIDE);
                newRace->setGameMode(kGAMEMODE_FREERIDE);
                newRace->submit();
                SSXApp->getGameManager()->initGameMode(kGAMEEVENT_FREERIDE);
                SSXApp->getGame()->getAI()->initFreeride();
                mission->nextSessionID = 1;
                SSXApp->getGame()->setState(1, 1, 0);
                SSXApp->getGame()->partialRestart();
                SSXApp->getGame()->getAI()->Players[0]->putAtStartpoint(1, kPATH_START_Session);
                SSXApp->getGame()->getAI()->Players[0]->cleanupAfterPutAt(true);
                break;
            }
            case kDialogGiveUp:
                closeOverlays();
                SSXApp->getGame()->getAI()->Players[0]->quitEvent();
                break;
            case kDialogSavePrompt: {
                mRemovePDA = 0;
                cUIEngine* engine = SSXApp->getGame()->getUI();
                cUIState* state = new ("Save Profile", 0x100, 0) cOVState_PROFILE(mpEngine, mCurrentCtrl, 0x18);
                state->mAttrBits.mMode = kPENDINGNEXT;
                engine->mStateStack.pushSpecial(state, false, false);
                break;
            }
            }
            break;
        case kAnswer_No:
            if (mDialogType != kDialogSavePrompt) {
                getEngine()->mStateStack.pop(1);
            } else {
                mRemovePDA = 1;
                SSXApp->getGame()->exit(false);
            }
            break;
        }
        break;
    case kONPREV:
        if (mDialogType != kDialogSavePrompt) {
            playTransitionOut(this);
            getEngine()->mStateStack.pop(1);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovtemplatedialog", onUpdate__13cOVState_QUIT);
#ifdef SKIP_ASM
// Online the game waits only so long for a player who pauses.
void cOVState_QUIT::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        if (gameComm->isTimeUp()) {
            int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
            if (frame != cUIScreen::kNoFrame) {
                mpScreen->playFrame(frame, 1);
            }
            getEngine()->mStateStack.pop(1);
        }
    }
}
#endif
