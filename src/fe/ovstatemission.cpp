#include "common.h"
#include "pc_hook.h"
#include "be/beintscore.h"
#include "ui/uiengine.h"
#include "wscript/wscriptman.h"
#include "main/game.h"
#include "sound/ssxaudio.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstatetoptimes.h"
#include "fe/ovstatebigchallenge.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "fe/ovstatemanager.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "bx/bxutil.h"
#include "fe/fereal.h"
#include "fe/ovstatepause.h"
#include "fe/ovstates.h"
#include "main/ssxappdtor.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"

//100%
INCLUDE_ASM("fe/ovstatemission", onCreateScreen__19cOVState_ENTERLODGE);
#ifdef SKIP_ASM
/**
 * Builds the Enter Lodge prompt ("98enterlodge"), adds the PDA template and runs the base overlay set-up.
 */
void cOVState_ENTERLODGE::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("98enterlodge"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVStateManager::addPDATemplate();
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onGainFocus__19cOVState_ENTERLODGEP8cUIState);
#ifdef SKIP_ASM
/**
 * Tags the Yes / No items with their choice ids, then runs the base focus handling.
 *
 * "yes" gets miscData 0 and "no" 1, then cUIState::onGainFocus(self, pPrevState).
 *
 * @param pPrevState  the state that had the focus before (passed on)
 */
void cOVState_ENTERLODGE::onGainFocus(cUIState* pPrevState)
{
    cUIThing* obj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("yes"));
    if (((void*)obj) != 0) {
        obj->mMiscData = 0;
    }
    obj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("no"));
    if (((void*)obj) != 0) {
        obj->mMiscData = 1;
    }
    cUIState::onGainFocus(pPrevState);
}
#endif


//100%
INCLUDE_ASM("fe/ovstatemission", onDestroyScreen__19cOVState_ENTERLODGE);
#ifdef SKIP_ASM
/**
 * Destroys the enter-lodge overlay's screens: clears the word at +0x50, then runs cOVState::onDestroyScreen().
 */
void cOVState_ENTERLODGE::onDestroyScreen()
{
    mRestoreCutSceneMode = 0;
    cOVState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetMenu__19cOVState_ENTERLODGEP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Picks the Enter Lodge menu's button feedback: Square and Circle animate silently.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (8 Square, 9 Circle)
 * @return 0x100 (animation only) for events 8 and 9, else 0x101 (animation and sound)
 */
// Key filter: keys 8 and 9 return 0x100, every other key 0x101.
int cOVState_ENTERLODGE::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/ovstatemission", onWidgetEvent__19cOVState_ENTERLODGEP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the Enter Lodge prompt: Yes leaves the race for the lodge, No or Triangle closes the prompt.
 *
 * Cross and Triangle first set word +0x8 of Game->mCurrentState (flag->active here) to 1. Yes (choice 0) sets
 * the front-end start state cRealFE::mStartState to 0x27, which cRealFE::loadStartState turns into the lodge state, and
 * exits the game (cGame_exit). No (1) and Triangle set mRemovePDA (+0x54, called done here) and close the
 * state.
 *
 * @param widget  the item (On Tour pWidget); ignored when null
 * @param msg  the widget event: kONNEXT Cross, kONPREV Triangle
 */
void cOVState_ENTERLODGE::onWidgetEvent(cUIThing* widget, unsigned int msg)
{
    if (((void*)widget) != 0) {
        switch (msg) {
        case cUIState::kONNEXT:
            ((SSXApp->Game)->mCurrentState)->mOverlayDone = 1;
            switch (widget->mMiscData) {
            case 0:
                {
                    cGame* game = SSXApp->Game;
                    cRealFE::mStartState = 39;
                    game->exit(0);
                }
                break;
            case 1:
                mRemovePDA = 1;
                mpEngine->mStateStack.pop(1);
                break;
            }
            break;
        case cUIState::kONPREV:
            mRemovePDA = 1;
            ((SSXApp->Game)->mCurrentState)->mOverlayDone = 1;
            mpEngine->mStateStack.pop(1);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onCreateScreen__27cOVState_BIGCHALLENGE_START);
#ifdef SKIP_ASM
/**
 * Builds the Big Challenge offer screen ("63bc_start") and runs the base overlay set-up.
 */
void cOVState_BIGCHALLENGE_START::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("63bc_start"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onGainTransition__27cOVState_BIGCHALLENGE_STARTb);
#ifdef SKIP_ASM
/**
 * On the first call, fills in the offered Big Challenge's name and long description.
 *
 * For the mission id at +0x9C the mission interface (0xA) supplies "chalname" (getMissionName) and the
 * word-wrapped "ObjText" (getMissionLongDesc).
 *
 * @param gained  nonzero on the first call (On Tour bFirstTime)
 * @return always 0
 */
bool cOVState_BIGCHALLENGE_START::onGainTransition(bool gained)
{
    if (gained) {
        cBEMissionInterface* iface = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
        cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("chalname"));
        if (obj) {
            obj->setUnicodeString(iface->getMissionName(mMissionId));
        }
        obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ObjText"));
        if (obj) {
            obj->setUnicodeStringWrap(iface->getMissionLongDesc(mMissionId));
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetCreate__27cOVState_BIGCHALLENGE_STARTP8cUIThing);
#ifdef SKIP_ASM
/**
 * Tags the offer's Yes / No items with their choice ids ("yes" 0, "no" 1).
 *
 * @param item  the widget being created
 */
void cOVState_BIGCHALLENGE_START::onWidgetCreate(cUIThing* item)
{
    int id = item->mHashName;
    if (id == GetHashValue32("yes")) {
        item->mMiscData = 0;
    } else {
        int id2 = item->mHashName;
        if (id2 == GetHashValue32("no")) {
            item->mMiscData = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", getChallengeData__27cOVState_BIGCHALLENGE_START);
#ifdef SKIP_ASM
extern void* cWScriptMan_TheWScriptMan;

/**
 * Picks the mission the Big Challenge start overlay offers: the next entry of the mission menu queue, or the local
 * mission when the queue is empty.
 *
 * Reads the world-script manager's MissionMenuQueue with tMissionMenuQueue::getNextEntry; its entry's first word, or
 * else the manager's LocalMissionId, is stored as the overlay's mission id (+0x9C).
 */
void cOVState_BIGCHALLENGE_START::getChallengeData()
{
    int* queueEntry = (int*)((cWScriptMan*)cWScriptMan_TheWScriptMan)->MissionMenuQueue.getNextEntry();
    if (queueEntry != 0) {
        mMissionId = *queueEntry;
    } else {
        mMissionId = ((cWScriptMan*)cWScriptMan_TheWScriptMan)->LocalMissionId;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetMenu__27cOVState_BIGCHALLENGE_STARTP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Picks the offer menu's button feedback: only Cross animates and plays a sound.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (6 Cross)
 * @return 0x101 for kONNEXT, else 0
 */
int cOVState_BIGCHALLENGE_START::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetEvent__27cOVState_BIGCHALLENGE_STARTP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Answers the Big Challenge offer: Yes starts the challenge, No or Triangle declines it, and the overlay
 * closes.
 *
 * Yes (Cross on choice 0) queues WScriptMan operation 2 (cWScriptMan::restartLocalMission, probably a restart) when a challenge
 * already runs (cWScriptMan::isLocalMissionActive), else stores the offer's mission id (+0x9C) in cWScriptMan_TheWScriptMan +0x2A0 and queues
 * operation 1 (start, cWScriptMan::startLocalMission); it also sets the audio's mBigChallengeStarting (cSSXAudio::SetBigChallengeStarting). No
 * falls through to Triangle: store the id, queue operation 3 (decline, cWScriptMan::cancelLocalMission).
 * Both set the pending overlay action cOVStateManager::mStatus to 3 (close) and pop the pause-mode stack
 * cPauseState_Stack,
 * restoring the pause mask cPauseState_Flags.
 *
 * @param item  the selected item; ignored when null
 * @param msg  the widget event: kONNEXT Cross, kONPREV Triangle
 */
void cOVState_BIGCHALLENGE_START::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    if (PC_HOOK_HANDLED(career_prompt, 0, this, item, msg)) // PC: an online career's answer is a command (pc/ctm)
        return;
    switch (msg) {
    case cUIState::kONNEXT:
        if (item->mMiscData == 0) {
            if (((cWScriptMan*)cWScriptMan_TheWScriptMan)->isLocalMissionActive() != 0) {
                ((cWScriptMan*)cWScriptMan_TheWScriptMan)->restartLocalMission();
            } else {
                ((cWScriptMan*)cWScriptMan_TheWScriptMan)->LocalMissionId = mMissionId;
                ((cWScriptMan*)cWScriptMan_TheWScriptMan)->startLocalMission();
            }
            cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            cAudioInterface::bxAudio()->SetBigChallengeStarting();
            break;
        }
    case cUIState::kONPREV:
        ((cWScriptMan*)cWScriptMan_TheWScriptMan)->LocalMissionId = mMissionId;
        ((cWScriptMan*)cWScriptMan_TheWScriptMan)->cancelLocalMission();
        cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onCreateScreen__26cOVState_BIGCHALLENGE_FAIL);
#ifdef SKIP_ASM
/**
 * Creates the Big Challenge failed overlay's screen ("90bc_fail") and starts its animation.
 *
 * Sets mHashName to the hash of "90bc_fail", adds that screen to mpEngine for this state
 * (cUIEngine_addScreenByHashName) into mpScreen, plays it from frame 0 when it exists, then runs
 * cOVState::onCreateScreen. It is the onCreateScreen slot of this overlay's vtable cOVState_BIGCHALLENGE_FAIL_vtbl.
 */
void cOVState_BIGCHALLENGE_FAIL::onCreateScreen()
{
    cUIEngine* engine;
    cUIScreen* screen;
    mHashName = GetHashValue32("90bc_fail");
    engine = mpEngine;
    screen = engine->addScreenByHashName(this, GetHashValue32("90bc_fail"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", getChallengeData__26cOVState_BIGCHALLENGE_FAIL);
#ifdef SKIP_ASM
/**
 * Takes the Big Challenge failed overlay's mission: the next entry of the mission menu queue.
 *
 * Stores the first word of tMissionMenuQueue::getNextEntry(&cWScriptMan_TheWScriptMan->MissionMenuQueue, 0x1C4) as the
 * mission id (+0x9C). Unlike cOVState_BIGCHALLENGE_START::getChallengeData it does not check for an empty queue (likely
 * bug if the queue can be empty: a null dereference).
 */
void cOVState_BIGCHALLENGE_FAIL::getChallengeData()
{
    mMissionId = *(int*)((cWScriptMan*)cWScriptMan_TheWScriptMan)->MissionMenuQueue.getNextEntry();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetCreate__26cOVState_BIGCHALLENGE_FAILP8cUIThing);
#ifdef SKIP_ASM
/**
 * Tags the Big Challenge failed overlay's buttons as they are created: "yes_b" gets misc data 0, "no_b" 1 and "info" 2.
 *
 * Compares the widget's hash name (+0x38) with the hashes of the three names and stores the index in its misc data
 * (+0x18), which cOVState_BIGCHALLENGE_FAIL::onWidgetEvent switches on.
 *
 * @param item  the widget being created
 */
void cOVState_BIGCHALLENGE_FAIL::onWidgetCreate(cUIThing* item)
{
    int id = item->mHashName;
    if (id == GetHashValue32("yes")) {
        item->mMiscData = 0;
    } else {
        int id2 = item->mHashName;
        if (id2 == GetHashValue32("no")) {
            item->mMiscData = 1;
        } else {
            int id3 = item->mHashName;
            if (id3 == GetHashValue32("info")) {
                item->mMiscData = 2;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetMenu__26cOVState_BIGCHALLENGE_FAILP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu-event filter of the Big Challenge failed overlay: kONNEXT gets 0x101 (animation and sound), every other
 * event 0.
 *
 * @param menu  unused
 * @param event  the menu event
 * @return 0x101 for kONNEXT, else 0
 */
int cOVState_BIGCHALLENGE_FAIL::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatemission", onWidgetEvent__26cOVState_BIGCHALLENGE_FAILP8cUIThingUi);
#ifdef SKIP_ASM
struct cUIScreen;

/**
 * Handles the Big Challenge failed overlay's buttons: retry restarts the challenge, info opens overlay 29, and anything
 * else (no, back) gives the challenge up.
 *
 * Ignored for a null @p item. kONNEXT (select) on "yes_b" (misc data 0) puts the mission id (+0x9C) into
 * cWScriptMan_TheWScriptMan + 0x2A0, restarts it (cWScriptMan::restartLocalMission), pops this state from mpEngine's
 * state stack (cUIStateStack::pop), pops the pause-mode stack (cPauseState_Stack / cPauseState_StackIdx) into cPauseState_Flags and calls
 * cSSXAudio::SetBigChallengeStarting on the audio object. On "info" (misc data 2) it opens overlay 29
 * (cOVStateManager::triggerOverlay) and
 * stays. kONPREV (back) first plays mpScreen's "TransitionOut_b" frame when it has one. kONPREV, and kONNEXT on any
 * other widget, then cancel the challenge (cWScriptMan::cancelLocalMission), pop the state and restore
 * cPauseState_Flags the same way. Other events do nothing.
 *
 * @param item  the widget; its misc data (+0x18) is set by cOVState_BIGCHALLENGE_FAIL::onWidgetCreate
 * @param msg  the widget event: 5 select, 6 back
 */
void cOVState_BIGCHALLENGE_FAIL::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    if (PC_HOOK_HANDLED(career_prompt, 1, this, item, msg)) // PC: an online career's answer is a command (pc/ctm)
        return;
    switch (msg) {
    case cUIState::kONNEXT: {
        int choice = item->mMiscData;
        if (choice == 0) {
            ((cWScriptMan*)cWScriptMan_TheWScriptMan)->LocalMissionId = mMissionId;
            ((cWScriptMan*)cWScriptMan_TheWScriptMan)->restartLocalMission();
            mpEngine->mStateStack.pop(1);
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            cAudioInterface::bxAudio()->SetBigChallengeStarting();
            return;
        }
        if (choice == 2) {
            cOVStateManager::triggerOverlay(kOVSTATE_BIGCHALLENGE_START);
            return;
        }
        break;
    }
    case cUIState::kONPREV: {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame & 0xFFFF, 1);
        }
        break;
    }
    default:
        return;
    }
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->cancelLocalMission();
    mpEngine->mStateStack.pop(1);
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
}
#endif
