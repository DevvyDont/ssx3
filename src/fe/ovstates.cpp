#include "vtable.h"
#include "common.h"
#include "pc_hook.h"
#include "ui/uistate.h"
#include "ui/uimenu.h"
#include "util/locale.h"
#include "be/beintmission.h"
#include "ui/uitextscroll.h"
#include "ui/uiicon.h"
#include "sound/ssxaudio.h"
#include "main/gamestate.h"
#include "ui/uitext.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "fe/ovstatemap.h"
#include "ui/uiengine.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "fe/ovstate.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "visualfx/cutscenetransitionman.h"
#include "ui/uiscreen.h"
#include "bx/bxstring.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintoption.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/messagecenter.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstates.h"
#include "be/beintscore.h"
#include "be/beintreward.h"
#include "main/gamemode.h"
#include "replay/replay.h"
#include "be/beintnewrace.h"
#include "fe/ovtemplatedialog.h"
#include "fe/ovstatereplay.h"
#include "fe/ovstatepause.h"
#include "fe/ovstateeventresults.h"
#include "fe/ovstatetransport.h"
#include "ai/player.h"
#include "fe/ovstatebigchallenge.h"
#include "wscript/wscriptman.h"
#include "be/beintsavefile.h"
#include "fe/hudradar.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstateheat.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatetoptimes.h"
#include "fe/uitemplatemap.h"
#include "fe/ovstateautosave.h"
#include "fe/ovstateprofile.h"
#include "fe/ovstatesaveoptions.h"
#include "fe/ovstatesavereplay.h"

#ifdef SKIP_ASM
extern "C" void onDestroyScreen__8cOVState(cOVState* self);
#endif

//100%
INCLUDE_ASM("fe/ovstates", onCreateScreen__8cOVState);
#ifdef SKIP_ASM
/**
 * Common overlay set-up: leaves cut-scene TV mode and tells the HUD an overlay opened.
 *
 * If the game's CutSceneTransitionMan is not in regular mode (mCurrentState), forces regular mode
 * (cCutSceneTransitionMan::ForceToRegularMode) and sets mRestoreCutSceneMode when it was in, or going to, cut-scene mode. Then calls
 * virtual slot 24 of the "hud" state with (3, 0).
 */
void cOVState::onCreateScreen()
{
    mRestoreCutSceneMode = 0;
    cGame* game = SSXApp->Game;
    if (((char*)game) != 0) {
        cCutSceneTransitionMan* cutSceneMan = game->CutSceneTransitionMan;
        int mode = cutSceneMan->mCurrentState;
        if (mode != cCutSceneTransitionMan::kRegularMode) {
            cutSceneMan->ForceToRegularMode();
            if (mode == cCutSceneTransitionMan::kCutSceneMode
                || mode == cCutSceneTransitionMan::kTransitionToCutSceneMode) {
                mRestoreCutSceneMode = 1;
            }
        }
    }
    cUIState* obj = (cUIState*)mpEngine->mStateStack.findState(GetHashValue32("hud"));
    if (obj != 0) {
        obj->handleEvent(3, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onDestroyScreen__8cOVState);
#ifdef SKIP_ASM
/**
 * Common overlay tear-down: restores cut-scene TV mode, tells the HUD, removes the PDA template.
 *
 * Undoes cOVState::onCreateScreen (cCutSceneTransitionMan::ForceToCutSceneMode when mRestoreCutSceneMode is set; "hud" slot 24 with (4, 0)),
 * calls cOVStateManager_removePDATemplate when mRemovePDA is set, then cUIState::onDestroyScreen.
 */
void cOVState::onDestroyScreen()
{
    if (mRestoreCutSceneMode != 0) {
        cGame* game = SSXApp->Game;
        if (((char*)game) != 0) {
            game->CutSceneTransitionMan->ForceToCutSceneMode();
            mRestoreCutSceneMode = 0;
        }
    }
    cUIState* obj = (cUIState*)mpEngine->mStateStack.findState(GetHashValue32("hud"));
    if (obj != 0) {
        obj->handleEvent(4, 0);
    }
    if (mRemovePDA != 0) {
        cOVStateManager_removePDATemplate();
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onUpdate_HandleIncomingChat__8cOVState);
#ifdef SKIP_ASM
extern "C" int cGameComm_getQueuedChat(cGameComm* a, char* name, int len);

/**
 * Prints an incoming in-race chat message on an in-game state's screen.
 *
 * Only online (cBENetworkInterface_networkOpt.bIsNetworkGame) with a screen and a connected cGameComm. When a
 * chat packet is queued (cGameComm_getQueuedChat into mszChatBuff), hides "helptext" and "helptexts" and shows "textScrollChat"
 * with "<opponent's name>: <message>" (the network options' strOpponentName), scrolled by trimAndRestoreTextScroll from the
 * scroll's counters at +0xC4/+0xC6/+0xC8. The 0x41 size passed for the 0x40-byte buffer is not checked by
 * cGameComm::readPacket, which copies the whole payload (up to 236 bytes).
 *
 * @return 1 when a chat message was shown, else 0 (On Tour returns bool)
 */
// PORT: the session pointer is passed through cGameComm_getQueuedChat's int parameter.
int cOVState::onUpdate_HandleIncomingChat()
{
    int ret = 0;
    SSXApp->BE->getInterface(7);
    tBENetworkDB* net = &cBENetworkInterface_networkOpt;
    if (net->bIsNetworkGame != 0 && mpScreen != 0) {
        cGameComm* sess = cGameComm_mGameComm;
        if (sess != 0 && sess->mConnected != 0) {
            char* name = mszChatBuff;
            if (cGameComm_getQueuedChat(sess, name, 65) != 0) {
                cUIThing* helpText = mpScreen->getObjectByHashName(GetHashValue32("helptext"));
                if (helpText != 0)
                    helpText->setVisible(0);
                cUIThing* helpTexts = mpScreen->getObjectByHashName(GetHashValue32("helptexts"));
                if (helpTexts != 0)
                    helpTexts->setVisible(0);
                ret = 1;
                cUITextScroll* obj = (cUITextScroll*)mpScreen->getObjectByHashName(GetHashValue32("textScrollChat"));
                unsigned short origNumLines = obj->mLineSize;
                unsigned short selectedIndex = obj->mSelectedIndex;
                unsigned short linesOffset = obj->mLinesOffset;
                int none = origNumLines == 0;
                cBXString chatLine(net->strOpponentName);
                chatLine.Concat(": ");
                chatLine.Concat(name);
                obj->addAsciiString(chatLine.Str);
                trimAndRestoreTextScroll(obj, 40, 4, origNumLines, selectedIndex, linesOffset, none, 1);
                obj->setVisible(1);
            }
        }
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onWidgetEvent__8cOVStateP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Forwards an overlay widget event to the game's current state.
 *
 * Calls virtual slot 9 of Game->mCurrentState (+0x200) with the same arguments; nothing when there is no game
 * or state.
 *
 * @param pWidget  the widget the event is for, passed through
 * @param Event  UI event code, passed through
 */
void cOVState::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    cGame* w = SSXApp->Game;
    if (((char*)w) != 0) {
        cGameState* currentState = w->mCurrentState;
        if (((char*)currentState) != 0) {
            currentState->onWidgetEvent(pWidget, Event);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", triggerTextFade__8cOVStatePcT1);
#ifdef SKIP_ASM
extern "C" void playAnimation__8cUIThingP12cUIAnimationUcUsb(void* self, void* anim, int mode, int v, int a4);

/**
 * Plays a named animation on a named object of the overlay's screen.
 *
 * Looks both up by hash (the animation in the engine's animation bank at +0x50) and plays it with mode 3.
 *
 * @param objName  name of the screen object
 * @param animName  name of the animation
 */
void cOVState::triggerTextFade(char* objName, char* animName)
{
    void* obj = mpScreen->getObjectByHashName(GetHashValue32(objName));
    if (obj != 0) {
        cUIAnimationBank* bank = &mpEngine->mAnimBank;
        void* anim = bank->getAnimationByHashName(GetHashValue32(animName));
        if (anim != 0) {
            playAnimation__8cUIThingP12cUIAnimationUcUsb(obj, anim, 3, 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onCreateScreen__12cPDATemplate);
#ifdef SKIP_ASM
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...)
extern "C" void sprintf1_v(void* dst, int fmt, ...) __asm__("sprintf1");

static inline int Loc_PDA(int hash)
{
    cFELocale* obj = SSXApp->FELocale;
    return (int)obj->getStringByHash(hash);
}

static inline int div_PDA(int a, int b)
{
    return a / b;
}

/**
 * Creates the in-game PDA's screens ("PDATemplate" and the looping "bganim1") and fills in its temperature
 * readout.
 *
 * The temperature is -10 C minus (app update ticks / 3600) mod 15, so it drops by one degree a minute (at 60
 * updates a second) and wraps from -24 back to -10.
 */
void cPDATemplate::onCreateScreen()
{
    mHashName = 41;
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("PDATemplate"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("bganim1"), 0);
    if (screen != 0) {
        screen->playFrame(0, 1);
    }
    cUIText* text = (cUIText*)((char*)mpScreen->getObjectByHashName(GetHashValue32("temperature")));
    if (((char*)text) != 0) {
        int fmt = Loc_PDA(text->mStringID);
        if (fmt != 0) {
            char buf[48];
            sprintf1_v(buf, fmt, -10 - div_PDA(SSXApp->Tick, 3600) % 15, 67);
            text->setUnicodeString((const unsigned short*)buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_getResultsOverlay);
#ifdef SKIP_ASM
/**
 * Picks which results overlay to show for a game event and heat.
 *
 * The peak challenges (kGAMEEVENT_TIME_PEAK1 .. kGAMEEVENT_POINTS_PEAK3) give kOVSTATE_PEAKCHAL_RESULTS; races and
 * the rival challenges (kGAMEEVENT_RACE, kGAMEEVENT_RIVALTIME, kGAMEEVENT_RIVALPOINTS) or the final heat
 * (cGameModeMan::kFinalHeat) give kOVSTATE_FINAL_STANDINGS; anything else gives kOVSTATE_HEAT_STANDINGS.
 *
 * @param currentGameEvent  the current game event
 * @param currentHeat  the current heat
 * @return the overlay id (On Tour tOVStateEnum)
 */
extern "C" int cOVStateManager_getResultsOverlay(int currentGameEvent, int currentHeat)
{
    if (PC_HOOK_HANDLED(marathon_results, currentGameEvent)) // PC: an online Marathon run: every rider (pc/net)
        return kOVSTATE_FINAL_STANDINGS;
    if ((unsigned int)(currentGameEvent - kGAMEEVENT_TIME_PEAK1) < 6) {
        return kOVSTATE_PEAKCHAL_RESULTS;
    }
    if ((unsigned int)(currentGameEvent - kGAMEEVENT_RIVALTIME) < 2 || currentGameEvent == kGAMEEVENT_RACE
        || currentHeat == cGameModeMan::kFinalHeat) {
        return kOVSTATE_FINAL_STANDINGS;
    }
    return kOVSTATE_HEAT_STANDINGS;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_gotoOverlay);
#ifdef SKIP_ASM
static inline bool isKind_A8F8(int k, int v)
{
    return k == v;
}

/**
 * Opens the overlay that belongs to a game-flow state: the pre-event screen or the post-race results.
 *
 * Does nothing while a replay (other than state 10+) is playing. For kGFSM_PreEvent picks the replay
 * (kOVSTATE_REPLAY), race intro (kOVSTATE_HEAT_PREEVENT), multiplayer (kOVSTATE_MULTI_PREEVENT), challenge
 * (kOVSTATE_CHALLENGE_PREEVENT) or freestyle (kOVSTATE_FREESTYLE_PREEVENT) overlay; for kGFSM_PostEvent picks a
 * network, results (cOVStateManager_getResultsOverlay), reward (kOVSTATE_REWARDS) or kOVSTATE_TOPTIMES overlay, starts
 * the auto replay for non-rival events and, online, sets cGameComm_mGameComm's overlay timeout to 0x8CA0. With no
 * overlay chosen, sets cOVStateManager_mStatus to kOVSTATUS_EXIT instead of calling cOVStateManager_triggerOverlay.
 *
 * @param mode  the game-flow state (On Tour eGFState)
 */
extern "C" void cOVStateManager_gotoOverlay(int mode)
{
    int replayMode = *(int*)SSXApp->Game->Replay;
    int busy = replayMode != 0 && replayMode < 10;
    if (busy) return;
    int state = 0;
    cBE::getBE()->getInterface(0);
    int type = *(int*)SSXApp->GameModeMan;
    int sub = cBENewRaceInterface_newRace.cGameMode;
    int team = cBENewRaceInterface_newRace.cGamePath;
    int kind = cBENewRaceInterface_newRace.cGameEvent;
    switch (mode) {
    case kGFSM_PreEvent:
        cOVStateManager_mShowPeakPassOverlay = 0;
        if (cBESaveInterface::bDoReplay != 0) {
            state = kOVSTATE_REPLAY;
        } else if (sub == kGAMEMODE_FREERIDE) {
            cOVStateManager_mStatus = mode;
        } else {
            cOVStateManager_mStatus = kOVSTATUS_IDLE;
            if (kind == kGAMEEVENT_RACE) {
                state = kOVSTATE_HEAT_PREEVENT;
            } else if (team == mode) {
                state = kOVSTATE_MULTI_PREEVENT;
            } else {
                if (kind >= kGAMEEVENT_RIVALTIME && kind <= kGAMEEVENT_POINTS_PEAK3)
                    state = kOVSTATE_CHALLENGE_PREEVENT;
                else
                    state = kOVSTATE_FREESTYLE_PREEVENT;
            }
        }
        break;
    case kGFSM_PostEvent:
        PC_HOOK(freeride_overlay, &sub, &kind); // PC: a standalone free ride's results (pc/tracks/freeride.cpp)
        SSXApp->BE->getInterface(7);
        if (sub == kGAMEMODE_FREERIDE) {
            cOVStateManager_mStatus = sub;
            return;
        }
        cOVStateManager_mStatus = 0;
        cBEScoreInterface* scoreIface = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
        cBERewardInterface* rewardIface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
        int any = 0;
        if (scoreIface->mNewTrackHighScoreIndex[0] >= 0 || scoreIface->mNewTrackHighScoreIndex[1] >= 0) any = 1;
        if (any) {
            // PC: an online race has no records screen, as the 2003 network game had none (pc/net/race.cpp)
            if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 || PC_HOOK_HANDLED(net_results_records, kind)) {
                state = cOVStateManager_getResultsOverlay(kind, type);
            } else {
                cOVStateManager_mMiscData = 0;
                state = kOVSTATE_TOPTIMES;
            }
        } else {
            if (rewardIface->getTotalNumUserAwards() > 0 || rewardIface->mLastEventCashReward != 0) {
                state = kOVSTATE_REWARDS;
            } else {
                state = cOVStateManager_getResultsOverlay(kind, type);
            }
        }
        PC_HOOK(career_rewards, kind, type, &state); // PC: an online career's event: this rider's awards (pc/ctm)
        int z = !isKind_A8F8(kind, 6) && !isKind_A8F8(kind, 7) && !isKind_A8F8(kind, 8) && !isKind_A8F8(kind, 9) &&
                !isKind_A8F8(kind, 10) && !isKind_A8F8(kind, 11);
        if (z) SSXApp->Game->Replay->startAutoReplay();
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) cGameComm_mGameComm->mOverlayTimeout = 36000;
        break;
    }
    if (state == kOVSTATE_NULL) {
        cOVStateManager_mStatus = kOVSTATUS_EXIT;
    } else {
        cOVStateManager_triggerOverlay(state);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerOverlay);
#ifdef SKIP_ASM
// Dialog/state factory: builds the UI state for `type` (the cases inline the state constructors over
// the cUIState base ctor cUIState_cUIState) and pushes it on the front-end state stack.
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
extern "C" void* cUIState_cUIState(void* self, void* mgr);
extern "C" void* __19cOVState_SAVEREPLAYP9cUIEngine12tOVStateEnum(void* self, void* mgr, int type);
extern "C" void* __20cOVState_SAVEOPTIONSP9cUIEngine12tOVStateEnum(void* self, void* mgr, int type);
extern "C" void* __22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum(void* self, void* mgr, int type);
extern "C" void* __16cOVState_PROFILEP9cUIEngineUci(void* self, void* mgr, int type, int a3);
extern "C" void* __17cOVState_AUTOSAVEP9cUIEnginei(void* self, void* mgr, int type);
struct sDlgSlot_AB50 {
    int v[2];
    sDlgSlot_AB50() {}
};

inline void* operator new[](unsigned int, void* p) { return p; }
extern unsigned short str_sp_b[];

/**
 * Creates the in-game overlay state of the given type and pushes it onto the game UI's state stack.
 *
 * Each type 1-0x28 builds its own cOVState subclass ("cOVStateOverlay"). There is no default case: any other
 * type
 * leaves the result null and the flag write after the chain dereferences it.
 *
 * @param type  the overlay (On Tour tOVStateEnum overlay)
 */
extern "C" void cOVStateManager_triggerOverlay(int type)
{
    cUIState* result = 0;
    cUIEngine* mgr = SSXApp->Game->UI;
#if RETAIL_VTABLES
    if (type == kOVSTATE_PAUSE_COMPETE) {
        cOVTemplate_PauseMenu* overlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_COMPETE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mpThread = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_BIGCHAL) {
        cOVTemplate_PauseMenu* overlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_BIGCHAL_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mpThread = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_FREERIDE) {
        cOVTemplate_PauseMenu* overlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_FREERIDE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mpThread = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_SPOKE) {
        cOVTemplate_PauseMenu* overlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_SPOKE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mpThread = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_QUICKPLAY) {
        cOVTemplate_PauseMenu* overlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_QUICKPLAY_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mpThread = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_ONLINE) {
        cOVTemplate_PauseMenu* overlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_ONLINE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mpThread = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_OPTIONS) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_OPTIONS_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_HEAT_PREEVENT) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_HEAT_PREEVENT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_FREESTYLE_PREEVENT) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_FREESTYLE_PREEVENT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_HEAT_STANDINGS) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_HEAT_STANDINGS_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_FINAL_STANDINGS) {
        cOVState* overlay = (cOVState*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_FINAL_STANDINGS_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_RACE_FINISHOV) {
        cOVState_RACE_FINISHOV* overlay = (cOVState_RACE_FINISHOV*)((char*)operator new(164, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, overlay) = (void**)cOVState_RACE_FINISHOV_vtbl;
        overlay->mCanContinue = 0x1;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mHashName = GetHashValue32("finishov");
        result = overlay;
    }
    if (type == kOVSTATE_BASSSP_QUAL_FINISHOV) {
        cOVState_BASSSP_QUAL_FINISHOV* overlay = (cOVState_BASSSP_QUAL_FINISHOV*)((char*)operator new(164,
                "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, overlay) = (void**)cOVState_BASSSP_QUAL_FINISHOV_vtbl;
        overlay->mCanContinue = 0x1;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mHashName = GetHashValue32("finishov");
        result = overlay;
    }
    if (type == kOVSTATE_EMPTY) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_EMPTY_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_TOPTIMES) {
        cOVState* overlay = (cOVState*)((char*)operator new(164, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_TOPTIMES_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_REWARDS) {
        cOVState* overlay = (cOVState*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_REWARDS_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_REPLAY) {
        cOVState* overlay = (cOVState*)((char*)operator new(184, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_REPLAY_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_SAVEREPLAY) {
        result = (cUIState*)__19cOVState_SAVEREPLAYP9cUIEngine12tOVStateEnum(operator new(628, "cOVStateOverlay", 0, 0), mgr,
                                                                    18);
    }
    if (type == kOVSTATE_SAVEOPTIONS) {
        result = (cUIState*)__20cOVState_SAVEOPTIONSP9cUIEngine12tOVStateEnum(operator new(628, "cOVStateOverlay", 0, 0), mgr,
                                                                      19);
    }
    if (type == kOVSTATE_CHALLENGE_PREEVENT) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_CHALLENGE_PREEVENT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_MULTI_PREEVENT) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_MULTI_PREEVENT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PEAKCHAL_RESULTS) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PEAKCHAL_RESULTS_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_RESTART) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_RESTART_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mDialogType = cOVTemplate_Dialog::kDialogRestart;
        result = overlay;
    }
    if (type == kOVSTATE_QUIT) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_QUIT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mDialogType = cOVTemplate_Dialog::kDialogQuit;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_RESTARTCHALLENGE) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_RESTARTCHALLENGE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mDialogType = cOVTemplate_Dialog::kDialogRestartChallenge;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_QUITCHALLENGE) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_QUITCHALLENGE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mDialogType = cOVTemplate_Dialog::kDialogQuitChallenge;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_QUITCOMPETITION) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_QUITCOMPETITION_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mDialogType = cOVTemplate_Dialog::kDialogQuitCompetition;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_GIVEUP) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_GIVEUP_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mDialogType = cOVTemplate_Dialog::kDialogGiveUp;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_BIGCHALLENGE_START) {
        cOVState* overlay = (cOVState*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_BIGCHALLENGE_START_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        ((cOVState_BIGCHALLENGE_START*)overlay)->getChallengeData();
        result = overlay;
    }
    if (type == kOVSTATE_BIGCHALLENGE_FAIL) {
        cOVState* overlay = (cOVState*)((char*)operator new(164, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_BIGCHALLENGE_FAIL_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        ((cOVState_BIGCHALLENGE_FAIL*)overlay)->getChallengeData();
        result = overlay;
    }
    if (type == kOVSTATE_ENTERLODGE) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_ENTERLODGE_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_MAP) {
        cOVState* overlay = (cOVState*)((char*)operator new(468, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, overlay) = (void**)cOVState_MAP_vtbl;
        new (((char*)overlay) + 0x9C) sDlgSlot_AB50[8];
        result = overlay;
    }
    if (type == kOVSTATE_TRANSPORT) {
        cOVState_TRANSPORT* overlay = (cOVState_TRANSPORT*)((char*)operator new(912, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_TRANSPORT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->mMap.init();
        result = overlay;
    }
    if (type == kOVSTATE_MESSAGECENTER) {
        result = (cUIState*)__22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum(operator new(0x180, "cOVStateOverlay", 0, 0),
                                                                          mgr, 34);
    }
    if (type == kOVSTATE_TOURNAMENT_STANDINGS) {
        cOVState* overlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_TOURNAMENT_STANDINGS_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PROFILE) {
        result = (cUIState*)__16cOVState_PROFILEP9cUIEngineUci(operator new(636, "cOVStateOverlay", 0, 0), mgr, 36, 42);
    }
    if (type == kOVSTATE_AUTOSAVE) {
        result = (cUIState*)__17cOVState_AUTOSAVEP9cUIEnginei(operator new(564, "cOVStateOverlay", 0, 0), mgr, 37);
    }
    if (type == kOVSTATE_SAVEPROMPT) {
        cOVTemplate_Dialog* overlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_SAVEPROMPT_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mDialogType = cOVTemplate_Dialog::kDialogSavePrompt;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PAUSE_ONLINE_ERROR) {
        cOVState_PAUSE_ONLINE_ERROR* overlay = (cOVState_PAUSE_ONLINE_ERROR*)((char*)operator new(164,
                "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PAUSE_ONLINE_ERROR_vtbl;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        overlay->mbShouldDisplayAuxInfo = 0x1;
        overlay->mOVID = type;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        overlay->miStartPingTick = 0;
        result = overlay;
    }
    if (type == kOVSTATE_PRIVATEMESSAGE) {
        cOVState* overlay = (cOVState*)((char*)operator new(228, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(overlay, mgr);
        overlay->mOVID = type;
        *(unsigned short*)overlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, overlay) = (void**)cOVState_PRIVATEMESSAGE_vtbl;
        overlay->mDoneTransition = 0;
        overlay->mAllowPauseMenu = false;
        overlay->mRemovePDA = 0;
        result = overlay;
    }
#else
    if (type == kOVSTATE_PAUSE_COMPETE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_COMPETE(mgr, kOVSTATE_PAUSE_COMPETE);
    if (type == kOVSTATE_PAUSE_BIGCHAL)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_BIGCHAL(mgr, kOVSTATE_PAUSE_BIGCHAL);
    if (type == kOVSTATE_PAUSE_FREERIDE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_FREERIDE(mgr, kOVSTATE_PAUSE_FREERIDE);
    if (type == kOVSTATE_PAUSE_SPOKE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_SPOKE(mgr, kOVSTATE_PAUSE_SPOKE);
    if (type == kOVSTATE_PAUSE_QUICKPLAY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_QUICKPLAY(mgr, kOVSTATE_PAUSE_QUICKPLAY);
    if (type == kOVSTATE_PAUSE_ONLINE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE(mgr, kOVSTATE_PAUSE_ONLINE);
    if (type == kOVSTATE_PAUSE_OPTIONS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_OPTIONS(mgr, kOVSTATE_PAUSE_OPTIONS);
    if (type == kOVSTATE_HEAT_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_PREEVENT(mgr, kOVSTATE_HEAT_PREEVENT);
    if (type == kOVSTATE_FREESTYLE_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_FREESTYLE_PREEVENT(mgr, kOVSTATE_FREESTYLE_PREEVENT);
    if (type == kOVSTATE_HEAT_STANDINGS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_STANDINGS(mgr, kOVSTATE_HEAT_STANDINGS);
    if (type == kOVSTATE_FINAL_STANDINGS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_FINAL_STANDINGS(mgr, kOVSTATE_FINAL_STANDINGS);
    if (type == kOVSTATE_RACE_FINISHOV)
        result = new ("cOVStateOverlay", 0, 0) cOVState_RACE_FINISHOV(mgr, kOVSTATE_RACE_FINISHOV);
    if (type == kOVSTATE_BASSSP_QUAL_FINISHOV)
        result = new ("cOVStateOverlay", 0, 0) cOVState_BASSSP_QUAL_FINISHOV(mgr, kOVSTATE_BASSSP_QUAL_FINISHOV);
    if (type == kOVSTATE_EMPTY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_EMPTY(mgr, kOVSTATE_EMPTY);
    if (type == kOVSTATE_TOPTIMES)
        result = new ("cOVStateOverlay", 0, 0) cOVState_TOPTIMES(mgr, kOVSTATE_TOPTIMES);
    if (type == kOVSTATE_REWARDS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_REWARDS(mgr, kOVSTATE_REWARDS);
    if (type == kOVSTATE_REPLAY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_REPLAY(mgr, kOVSTATE_REPLAY);
    if (type == kOVSTATE_SAVEREPLAY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_SAVEREPLAY(mgr, kOVSTATE_SAVEREPLAY);
    if (type == kOVSTATE_SAVEOPTIONS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_SAVEOPTIONS(mgr, kOVSTATE_SAVEOPTIONS);
    if (type == kOVSTATE_CHALLENGE_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_CHALLENGE_PREEVENT(mgr, kOVSTATE_CHALLENGE_PREEVENT);
    if (type == kOVSTATE_MULTI_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_MULTI_PREEVENT(mgr, kOVSTATE_MULTI_PREEVENT);
    if (type == kOVSTATE_PEAKCHAL_RESULTS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PEAKCHAL_RESULTS(mgr, kOVSTATE_PEAKCHAL_RESULTS);
    if (type == kOVSTATE_RESTART)
        result = new ("cOVStateOverlay", 0, 0) cOVState_RESTART(mgr, kOVSTATE_RESTART);
    if (type == kOVSTATE_QUIT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_QUIT(mgr, kOVSTATE_QUIT);
    if (type == kOVSTATE_RESTARTCHALLENGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_RESTARTCHALLENGE(mgr, kOVSTATE_RESTARTCHALLENGE);
    if (type == kOVSTATE_QUITCHALLENGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_QUITCHALLENGE(mgr, kOVSTATE_QUITCHALLENGE);
    if (type == kOVSTATE_QUITCOMPETITION)
        result = new ("cOVStateOverlay", 0, 0) cOVState_QUITCOMPETITION(mgr, kOVSTATE_QUITCOMPETITION);
    if (type == kOVSTATE_GIVEUP)
        result = new ("cOVStateOverlay", 0, 0) cOVState_GIVEUP(mgr, kOVSTATE_GIVEUP);
    if (type == kOVSTATE_BIGCHALLENGE_START)
        result = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_START(mgr, kOVSTATE_BIGCHALLENGE_START);
    if (type == kOVSTATE_BIGCHALLENGE_FAIL)
        result = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_FAIL(mgr, kOVSTATE_BIGCHALLENGE_FAIL);
    if (type == kOVSTATE_ENTERLODGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_ENTERLODGE(mgr, kOVSTATE_ENTERLODGE);
    if (type == kOVSTATE_MAP)
        result = new ("cOVStateOverlay", 0, 0) cOVState_MAP(mgr, kOVSTATE_MAP);
    if (type == kOVSTATE_TRANSPORT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_TRANSPORT(mgr, kOVSTATE_TRANSPORT);
    if (type == kOVSTATE_MESSAGECENTER)
        result = new ("cOVStateOverlay", 0, 0) cOVState_MESSAGECENTER(mgr, kOVSTATE_MESSAGECENTER);
    if (type == kOVSTATE_TOURNAMENT_STANDINGS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_TOURNAMENT_STANDINGS(mgr, kOVSTATE_TOURNAMENT_STANDINGS);
    if (type == kOVSTATE_PROFILE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PROFILE(mgr, 36, 42);
    if (type == kOVSTATE_AUTOSAVE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_AUTOSAVE(mgr, 37);
    if (type == kOVSTATE_SAVEPROMPT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_SAVEPROMPT(mgr, kOVSTATE_SAVEPROMPT);
    if (type == kOVSTATE_PAUSE_ONLINE_ERROR)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE_ERROR(mgr, kOVSTATE_PAUSE_ONLINE_ERROR);
    if (type == kOVSTATE_PRIVATEMESSAGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PRIVATEMESSAGE(mgr, kOVSTATE_PRIVATEMESSAGE);
#endif /* RETAIL_VTABLES */

    result->mAttrState = (result->mAttrState & ~0x3F00) | 0x100;
    mgr->mStateStack.pushSpecial(result, false, false);
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerPopup);
#ifdef SKIP_ASM
// Dialog/state factory: builds the UI state for `type` (the cases inline the state constructors over
// the cUIState base ctor cUIState_cUIState) and pushes it on the front-end state stack.
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
struct sDlgSlot_BAB8 {
    int v[2];
    sDlgSlot_BAB8() {}
};


/**
 * Creates the in-game overlay state of the given type and pushes it as a popup over the current UI state.
 *
 * Builds the same overlays as cOVStateManager_triggerOverlay, case by case for types 1-40: each is allocated as
 * "cOVStateOverlay" with its own size, gets the cUIState base constructor (cUIState_cUIState), its vtable, mOVID = @p type
 * and the overlay defaults. Types 18, 19, 34, 36 and 37 use their own constructors (cOVState_SAVEREPLAY::cOVState_SAVEREPLAY, cOVState_SAVEOPTIONS::cOVState_SAVEOPTIONS,
 * cOVState_MESSAGECENTER::cOVState_MESSAGECENTER, cOVState_PROFILE::cOVState_PROFILE with 42,
 * cOVState_AUTOSAVE::cOVState_AUTOSAVE), 29 and 30 load their challenge data (cOVState_BIGCHALLENGE_START::getChallengeData, cOVState_BIGCHALLENGE_FAIL::getChallengeData) and 33
 * initialises its map template at +0x9C (cUITemplate_MAP::init). Unlike cOVStateManager_triggerOverlay it records the state
 * that was current (cUIStateStack::getCurrentState) as the new state's mpParentState and pushes it with
 * cUIStateStack::pushPopup on the engine's state stack.
 *
 * There is no default case: any other type leaves the result null and the mpParentState write dereferences it (likely
 * bug, shared with cOVStateManager_triggerOverlay). Nothing in the program calls it.
 *
 * @param type  the overlay (On Tour tOVStateEnum overlay)
 */
extern "C" void cOVStateManager_triggerPopup(int type)
{
    cUIState* result = 0;
    cUIEngine* mgr = SSXApp->Game->UI;
    int cur = (int)mgr->mStateStack.getCurrentState();
#if RETAIL_VTABLES
    if (type == kOVSTATE_PAUSE_COMPETE) {
        cOVTemplate_PauseMenu* newOverlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_COMPETE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mpThread = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_BIGCHAL) {
        cOVTemplate_PauseMenu* newOverlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_BIGCHAL_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mpThread = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_FREERIDE) {
        cOVTemplate_PauseMenu* newOverlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_FREERIDE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mpThread = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_SPOKE) {
        cOVTemplate_PauseMenu* newOverlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_SPOKE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mpThread = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_QUICKPLAY) {
        cOVTemplate_PauseMenu* newOverlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_QUICKPLAY_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mpThread = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_ONLINE) {
        cOVTemplate_PauseMenu* newOverlay = (cOVTemplate_PauseMenu*)((char*)operator new(276, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_ONLINE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mpThread = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_OPTIONS) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_OPTIONS_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_HEAT_PREEVENT) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_HEAT_PREEVENT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_FREESTYLE_PREEVENT) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_FREESTYLE_PREEVENT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_HEAT_STANDINGS) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_HEAT_STANDINGS_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_FINAL_STANDINGS) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_FINAL_STANDINGS_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_RACE_FINISHOV) {
        cOVState_RACE_FINISHOV* newOverlay = (cOVState_RACE_FINISHOV*)((char*)operator new(164, "cOVStateOverlay", 0,
                                                                                           0));
        cUIState_cUIState(newOverlay, mgr);
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_RACE_FINISHOV_vtbl;
        newOverlay->mCanContinue = 0x1;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mHashName = GetHashValue32("finishov");
        result = newOverlay;
    }
    if (type == kOVSTATE_BASSSP_QUAL_FINISHOV) {
        cOVState_BASSSP_QUAL_FINISHOV* newOverlay = (cOVState_BASSSP_QUAL_FINISHOV*)((char*)operator new(164,
                "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_BASSSP_QUAL_FINISHOV_vtbl;
        newOverlay->mCanContinue = 0x1;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mHashName = GetHashValue32("finishov");
        result = newOverlay;
    }
    if (type == kOVSTATE_EMPTY) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_EMPTY_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_TOPTIMES) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(164, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_TOPTIMES_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_REWARDS) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_REWARDS_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_REPLAY) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(184, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_REPLAY_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_SAVEREPLAY) {
        result = (cUIState*)__19cOVState_SAVEREPLAYP9cUIEngine12tOVStateEnum(operator new(628, "cOVStateOverlay", 0, 0), mgr,
                                                                    18);
    }
    if (type == kOVSTATE_SAVEOPTIONS) {
        result = (cUIState*)__20cOVState_SAVEOPTIONSP9cUIEngine12tOVStateEnum(operator new(628, "cOVStateOverlay", 0, 0), mgr,
                                                                      19);
    }
    if (type == kOVSTATE_CHALLENGE_PREEVENT) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_CHALLENGE_PREEVENT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_MULTI_PREEVENT) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_MULTI_PREEVENT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PEAKCHAL_RESULTS) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PEAKCHAL_RESULTS_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_RESTART) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_RESTART_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogRestart;
        result = newOverlay;
    }
    if (type == kOVSTATE_QUIT) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_QUIT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogQuit;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_RESTARTCHALLENGE) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_RESTARTCHALLENGE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogRestartChallenge;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_QUITCHALLENGE) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_QUITCHALLENGE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogQuitChallenge;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_QUITCOMPETITION) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_QUITCOMPETITION_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogQuitCompetition;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_GIVEUP) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_GIVEUP_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogGiveUp;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_BIGCHALLENGE_START) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_BIGCHALLENGE_START_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        ((cOVState_BIGCHALLENGE_START*)newOverlay)->getChallengeData();
        result = newOverlay;
    }
    if (type == kOVSTATE_BIGCHALLENGE_FAIL) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(164, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_BIGCHALLENGE_FAIL_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        ((cOVState_BIGCHALLENGE_FAIL*)newOverlay)->getChallengeData();
        result = newOverlay;
    }
    if (type == kOVSTATE_ENTERLODGE) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_ENTERLODGE_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_MAP) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(468, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_MAP_vtbl;
        new (((char*)newOverlay) + 0x9C) sDlgSlot_BAB8[8];
        result = newOverlay;
    }
    if (type == kOVSTATE_TRANSPORT) {
        cOVState_TRANSPORT* newOverlay = (cOVState_TRANSPORT*)((char*)operator new(912, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_TRANSPORT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->mMap.init();
        result = newOverlay;
    }
    if (type == kOVSTATE_MESSAGECENTER) {
        result = (cUIState*)__22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum(operator new(0x180, "cOVStateOverlay", 0, 0),
                                                                          mgr, 34);
    }
    if (type == kOVSTATE_TOURNAMENT_STANDINGS) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(156, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_TOURNAMENT_STANDINGS_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PROFILE) {
        result = (cUIState*)__16cOVState_PROFILEP9cUIEngineUci(operator new(636, "cOVStateOverlay", 0, 0), mgr, 36, 42);
    }
    if (type == kOVSTATE_AUTOSAVE) {
        result = (cUIState*)__17cOVState_AUTOSAVEP9cUIEnginei(operator new(564, "cOVStateOverlay", 0, 0), mgr, 37);
    }
    if (type == kOVSTATE_SAVEPROMPT) {
        cOVTemplate_Dialog* newOverlay = (cOVTemplate_Dialog*)((char*)operator new(160, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_SAVEPROMPT_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mDialogType = cOVTemplate_Dialog::kDialogSavePrompt;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PAUSE_ONLINE_ERROR) {
        cOVState_PAUSE_ONLINE_ERROR* newOverlay = (cOVState_PAUSE_ONLINE_ERROR*)((char*)operator new(164,
                "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PAUSE_ONLINE_ERROR_vtbl;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        newOverlay->mbShouldDisplayAuxInfo = 0x1;
        newOverlay->mOVID = type;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        newOverlay->miStartPingTick = 0;
        result = newOverlay;
    }
    if (type == kOVSTATE_PRIVATEMESSAGE) {
        cOVState* newOverlay = (cOVState*)((char*)operator new(228, "cOVStateOverlay", 0, 0));
        cUIState_cUIState(newOverlay, mgr);
        newOverlay->mOVID = type;
        *(unsigned short*)newOverlay->mszChatBuff = str_sp_b[0];
        VPTR_OF(cListNode, newOverlay) = (void**)cOVState_PRIVATEMESSAGE_vtbl;
        newOverlay->mDoneTransition = 0;
        newOverlay->mAllowPauseMenu = false;
        newOverlay->mRemovePDA = 0;
        result = newOverlay;
    }
#else
    if (type == kOVSTATE_PAUSE_COMPETE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_COMPETE(mgr, kOVSTATE_PAUSE_COMPETE);
    if (type == kOVSTATE_PAUSE_BIGCHAL)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_BIGCHAL(mgr, kOVSTATE_PAUSE_BIGCHAL);
    if (type == kOVSTATE_PAUSE_FREERIDE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_FREERIDE(mgr, kOVSTATE_PAUSE_FREERIDE);
    if (type == kOVSTATE_PAUSE_SPOKE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_SPOKE(mgr, kOVSTATE_PAUSE_SPOKE);
    if (type == kOVSTATE_PAUSE_QUICKPLAY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_QUICKPLAY(mgr, kOVSTATE_PAUSE_QUICKPLAY);
    if (type == kOVSTATE_PAUSE_ONLINE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE(mgr, kOVSTATE_PAUSE_ONLINE);
    if (type == kOVSTATE_PAUSE_OPTIONS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_OPTIONS(mgr, kOVSTATE_PAUSE_OPTIONS);
    if (type == kOVSTATE_HEAT_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_PREEVENT(mgr, kOVSTATE_HEAT_PREEVENT);
    if (type == kOVSTATE_FREESTYLE_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_FREESTYLE_PREEVENT(mgr, kOVSTATE_FREESTYLE_PREEVENT);
    if (type == kOVSTATE_HEAT_STANDINGS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_STANDINGS(mgr, kOVSTATE_HEAT_STANDINGS);
    if (type == kOVSTATE_FINAL_STANDINGS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_FINAL_STANDINGS(mgr, kOVSTATE_FINAL_STANDINGS);
    if (type == kOVSTATE_RACE_FINISHOV)
        result = new ("cOVStateOverlay", 0, 0) cOVState_RACE_FINISHOV(mgr, kOVSTATE_RACE_FINISHOV);
    if (type == kOVSTATE_BASSSP_QUAL_FINISHOV)
        result = new ("cOVStateOverlay", 0, 0) cOVState_BASSSP_QUAL_FINISHOV(mgr, kOVSTATE_BASSSP_QUAL_FINISHOV);
    if (type == kOVSTATE_EMPTY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_EMPTY(mgr, kOVSTATE_EMPTY);
    if (type == kOVSTATE_TOPTIMES)
        result = new ("cOVStateOverlay", 0, 0) cOVState_TOPTIMES(mgr, kOVSTATE_TOPTIMES);
    if (type == kOVSTATE_REWARDS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_REWARDS(mgr, kOVSTATE_REWARDS);
    if (type == kOVSTATE_REPLAY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_REPLAY(mgr, kOVSTATE_REPLAY);
    if (type == kOVSTATE_SAVEREPLAY)
        result = new ("cOVStateOverlay", 0, 0) cOVState_SAVEREPLAY(mgr, kOVSTATE_SAVEREPLAY);
    if (type == kOVSTATE_SAVEOPTIONS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_SAVEOPTIONS(mgr, kOVSTATE_SAVEOPTIONS);
    if (type == kOVSTATE_CHALLENGE_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_CHALLENGE_PREEVENT(mgr, kOVSTATE_CHALLENGE_PREEVENT);
    if (type == kOVSTATE_MULTI_PREEVENT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_MULTI_PREEVENT(mgr, kOVSTATE_MULTI_PREEVENT);
    if (type == kOVSTATE_PEAKCHAL_RESULTS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PEAKCHAL_RESULTS(mgr, kOVSTATE_PEAKCHAL_RESULTS);
    if (type == kOVSTATE_RESTART)
        result = new ("cOVStateOverlay", 0, 0) cOVState_RESTART(mgr, kOVSTATE_RESTART);
    if (type == kOVSTATE_QUIT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_QUIT(mgr, kOVSTATE_QUIT);
    if (type == kOVSTATE_RESTARTCHALLENGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_RESTARTCHALLENGE(mgr, kOVSTATE_RESTARTCHALLENGE);
    if (type == kOVSTATE_QUITCHALLENGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_QUITCHALLENGE(mgr, kOVSTATE_QUITCHALLENGE);
    if (type == kOVSTATE_QUITCOMPETITION)
        result = new ("cOVStateOverlay", 0, 0) cOVState_QUITCOMPETITION(mgr, kOVSTATE_QUITCOMPETITION);
    if (type == kOVSTATE_GIVEUP)
        result = new ("cOVStateOverlay", 0, 0) cOVState_GIVEUP(mgr, kOVSTATE_GIVEUP);
    if (type == kOVSTATE_BIGCHALLENGE_START)
        result = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_START(mgr, kOVSTATE_BIGCHALLENGE_START);
    if (type == kOVSTATE_BIGCHALLENGE_FAIL)
        result = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_FAIL(mgr, kOVSTATE_BIGCHALLENGE_FAIL);
    if (type == kOVSTATE_ENTERLODGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_ENTERLODGE(mgr, kOVSTATE_ENTERLODGE);
    if (type == kOVSTATE_MAP)
        result = new ("cOVStateOverlay", 0, 0) cOVState_MAP(mgr, kOVSTATE_MAP);
    if (type == kOVSTATE_TRANSPORT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_TRANSPORT(mgr, kOVSTATE_TRANSPORT);
    if (type == kOVSTATE_MESSAGECENTER)
        result = new ("cOVStateOverlay", 0, 0) cOVState_MESSAGECENTER(mgr, kOVSTATE_MESSAGECENTER);
    if (type == kOVSTATE_TOURNAMENT_STANDINGS)
        result = new ("cOVStateOverlay", 0, 0) cOVState_TOURNAMENT_STANDINGS(mgr, kOVSTATE_TOURNAMENT_STANDINGS);
    if (type == kOVSTATE_PROFILE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PROFILE(mgr, 36, 42);
    if (type == kOVSTATE_AUTOSAVE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_AUTOSAVE(mgr, 37);
    if (type == kOVSTATE_SAVEPROMPT)
        result = new ("cOVStateOverlay", 0, 0) cOVState_SAVEPROMPT(mgr, kOVSTATE_SAVEPROMPT);
    if (type == kOVSTATE_PAUSE_ONLINE_ERROR)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE_ERROR(mgr, kOVSTATE_PAUSE_ONLINE_ERROR);
    if (type == kOVSTATE_PRIVATEMESSAGE)
        result = new ("cOVStateOverlay", 0, 0) cOVState_PRIVATEMESSAGE(mgr, kOVSTATE_PRIVATEMESSAGE);
#endif /* RETAIL_VTABLES */

    result->mpParentState = (cUIState*)cur;
    mgr->mStateStack.pushPopup(result);
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerPauseMenu);
#ifdef SKIP_ASM
extern void* cWScriptMan_TheWScriptMan;

static inline bool notMode4_0020CA10(signed char* g)
{
    return g[0x48] != 4;
}

/**
 * Pauses the game by opening the pause overlay that fits the current game.
 *
 * Online (cBENetworkInterface_networkOpt.bIsNetworkGame) it first, when cGameComm_mGameComm exists, sends the
 * controller-unplugged command (cGameComm::sendUnplugCmd) if SSXApp->Game's ControllerUnplugged is set, sends the pause command
 * (cGameComm::sendPauseCmd with 1) and starts mPauseTimeout = 3600 and mOverlayTimeout = 1800; then triggers
 * kOVSTATE_PAUSE_ONLINE. Offline: kOVSTATE_PAUSE_BIGCHAL while a local mission is active
 * (cWScriptMan::isLocalMissionActive), else kOVSTATE_PAUSE_COMPETE on kGAMEPATH_WORLDCIRCUIT outside
 * kGAMEMODE_FREERIDE, kOVSTATE_PAUSE_SPOKE in game state kGFSM_SectionLoad (mCurrentStateID), kOVSTATE_PAUSE_FREERIDE
 * in kGAMEMODE_FREERIDE and kOVSTATE_PAUSE_QUICKPLAY otherwise
 * (cGameMode and cGamePath of cBENewRaceInterface_newRace; the overlays through cOVStateManager_triggerOverlay).
 * Finally clears cOVTemplate_PauseMenu::mSelectedMenuIndex, the pause menu's remembered selection. The results of the
 * two cBE_getInterface__Fv calls (interfaces 0 and 7) are not used.
 *
 * cGame::update and cGame::updateUI call it after cOVStateManager_allowPauseMenu allows the pause menu.
 */
extern "C" void cOVStateManager_triggerPauseMenu(void)
{
    cBE::getBE()->getInterface(0);
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        cGameComm* net = cGameComm_mGameComm;
        if (net != 0) {
            cGame* game = SSXApp->Game;
            if (((char*)game) != 0 && game->ControllerUnplugged != 0) {
                net->sendUnplugCmd();
            }
            cGameComm_mGameComm->sendPauseCmd(true);
            cGameComm* n = cGameComm_mGameComm;
            n->mPauseTimeout = 3600;
            n->mOverlayTimeout = 1800;
        }
        cOVStateManager_triggerOverlay(kOVSTATE_PAUSE_ONLINE);
    } else if (((cWScriptMan*)cWScriptMan_TheWScriptMan)->isLocalMissionActive() != 0) {
        cOVStateManager_triggerOverlay(kOVSTATE_PAUSE_BIGCHAL);
    } else {
        signed char* raceDb = (signed char*)&cBENewRaceInterface_newRace;
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT && notMode4_0020CA10(raceDb)) {
            cOVStateManager_triggerOverlay(kOVSTATE_PAUSE_COMPETE);
        } else if (SSXApp->Game->mCurrentStateID == kGFSM_SectionLoad) {
            cOVStateManager_triggerOverlay(kOVSTATE_PAUSE_SPOKE);
        } else {
            if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE) {
                cOVStateManager_triggerOverlay(kOVSTATE_PAUSE_FREERIDE);
            } else {
                cOVStateManager_triggerOverlay(kOVSTATE_PAUSE_QUICKPLAY);
            }
        }
    }
    cOVTemplate_PauseMenu::mSelectedMenuIndex = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_replayOverlayActive);
#ifdef SKIP_ASM
extern "C" int findState__13cUIStateStackUi(void* stack, int hash);

/**
 * Tells whether a "64replay" state is on the game UI's state stack.
 *
 * @return 1 when cUIStateStack::findState finds the hash of "64replay" on SSXApp->Game->UI's stack, else 0
 */
extern "C" bool cOVStateManager_replayOverlayActive(void)
{
    char* stack = (char*)&SSXApp->Game->UI->mStateStack;
    return findState__13cUIStateStackUi(stack, GetHashValue32("64replay")) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_pauseOverlayActive);
#ifdef SKIP_ASM
/**
 * Tells whether the pause menu is open: whether a "cOVTemplate_PauseMenu" state is on the game UI's state stack.
 *
 * cGame::update checks it before updating the playback manager, and cOVStateManager_allowPauseMenu refuses the pause menu while it is
 * open.
 *
 * @return 1 when cUIStateStack::findState finds the hash of "cOVTemplate_PauseMenu", else 0
 */
extern "C" bool cOVStateManager_pauseOverlayActive(void)
{
    char* stack = (char*)&SSXApp->Game->UI->mStateStack;
    return findState__13cUIStateStackUi(stack, GetHashValue32("cOVTemplate_PauseMenu")) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_allowPauseMenu);
#ifdef SKIP_ASM
/**
 * Tells whether the pause menu may be opened now.
 *
 * No while the pause menu is already open (cOVStateManager_pauseOverlayActive). Otherwise asks the game UI's current state
 * (cUIStateStack::getCurrentState): with no state the answer is yes; a popup state (mAttrState bit 0, On Tour mIsPopup)
 * says no; any other state answers through its virtual slot 25 (cOVState::allowPauseMenu in the overlay vtables).
 *
 * @return nonzero when the pause menu may open
 */
extern "C" int cOVStateManager_allowPauseMenu(void)
{
    cUIEngine* mgr = SSXApp->Game->UI;
    if (cOVStateManager_pauseOverlayActive() == 0) {
        cOVState* topState = (cOVState*)mgr->mStateStack.getCurrentState();
        if (topState != 0) {
            if (topState->mAttrState & 1) {
                return 0;
            }
            return topState->allowPauseMenu();
        }
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerFinishOverlay);
#ifdef SKIP_ASM
/**
 * Opens the overlay that follows a finished event, or lets play resume when there is none.
 *
 * By cBENewRaceInterface_newRace's cGameMode and cGamePath: kGAMEMODE_RACE or kGAMEPATH_MULTIPLAYER trigger
 * kOVSTATE_RACE_FINISHOV; kGAMEMODE_SLOPESTYLE .. kGAMEMODE_HALFPIPE and kGAMEMODE_PNTSCHALLENGE
 * kOVSTATE_BASSSP_QUAL_FINISHOV (cOVStateManager_triggerOverlay; both are the "finishov" overlays); kGAMEMODE_FREERIDE
 * sets cOVStateManager_mStatus to kOVSTATUS_EXIT so the next cOVStateManager_update resumes play; any other mode
 * kOVSTATE_RACE_FINISHOV. The result
 * of cBE_getInterface__Fv (interface 0) is not used. cGFFinishlineState::update (load screen) calls it.
 */
extern "C" void cOVStateManager_triggerFinishOverlay(void)
{
    cBE::getBE()->getInterface(0);
    int mode = cBENewRaceInterface_newRace.cGameMode;
    int players = cBENewRaceInterface_newRace.cGamePath;
    PC_HOOK(freeride_overlay, &mode, (int*)0); // PC: a standalone free ride's finish (pc/tracks/freeride.cpp)
    if (mode == kGAMEMODE_RACE || players == kGAMEPATH_MULTIPLAYER) {
        cOVStateManager_triggerOverlay(kOVSTATE_RACE_FINISHOV);
    } else if ((mode >= kGAMEMODE_SLOPESTYLE && mode <= kGAMEMODE_HALFPIPE) || mode == kGAMEMODE_PNTSCHALLENGE) {
        cOVStateManager_triggerOverlay(kOVSTATE_BASSSP_QUAL_FINISHOV);
    } else if (mode == kGAMEMODE_FREERIDE) {
        cOVStateManager_mStatus = kOVSTATUS_EXIT;
    } else {
        cOVStateManager_triggerOverlay(kOVSTATE_RACE_FINISHOV);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_gotoNextOverlay);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



/**
 * Moves on from the overlay that just closed to the next one (or back to the game).
 *
 * Clears cOVStateManager_mStatus and switches on the current UI state's overlay id (+0x98): after results
 * (kOVSTATE_HEAT_STANDINGS, kOVSTATE_FINAL_STANDINGS, kOVSTATE_PEAKCHAL_RESULTS) acts on cOVStateManager_mMiscData
 * (open the map with style 1, restart via cGame_setState, show a replay, leave an online game with
 * cGameComm::localDisconnected and cGame_exit...); after kOVSTATE_TOPTIMES and kOVSTATE_REWARDS shows rewards or the
 * results overlay (cOVStateManager_getResultsOverlay); after the pre-event overlays (kOVSTATE_HEAT_PREEVENT,
 * kOVSTATE_FREESTYLE_PREEVENT, kOVSTATE_CHALLENGE_PREEVENT, kOVSTATE_MULTI_PREEVENT) sets mStatus to kOVSTATUS_EXIT so
 * the next update resumes play.
 */
// Continues after a result dialog closes, depending on the current overlay state and the pending dialog.
extern "C" void cOVStateManager_gotoNextOverlay(void)
{
    cOVStateManager_mStatus = kOVSTATUS_IDLE;
    cOVState* st = (cOVState*)((SSXApp)->Game)->UI->mStateStack.getCurrentState();
    cBE::getBE()->getInterface(0);
    int kind = cBENewRaceInterface_newRace.cGameEvent;
    int type = *(int*)SSXApp->GameModeMan;
    switch (st->mOVID) {
    case kOVSTATE_HEAT_STANDINGS:
    case kOVSTATE_FINAL_STANDINGS:
        switch (cOVStateManager_mMiscData) {
        case 3:
            SSXApp->Game->Replay->stopAutoReplay();
            cUITemplate_MAP::mMapStyle = 1;
            cOVStateManager_triggerOverlay(kOVSTATE_TRANSPORT);
            break;
        case 1:
            SSXApp->Game->Replay->stopAutoReplay();
            SSXApp->Game->setState(kGFSM_NextHeat, 0, 1);
            break;
        case 2:
            SSXApp->Game->Replay->stopAutoReplay();
            cOVStateManager_mStatus = kOVSTATUS_GOTOMAP;
            break;
        case 4:
            cOVStateManager_triggerOverlay(kOVSTATE_TOURNAMENT_STANDINGS);
            break;
        case 5:
            cOVStateManager_mIsPauseDialog = 0;
            cOVStateManager_triggerOverlay(kOVSTATE_RESTART);
            break;
        case 6:
            SSXApp->Game->Replay->stopAutoReplay();
            cOVStateManager_triggerOverlay(kOVSTATE_REPLAY);
            SSXApp->Game->Replay->startReplay(0, false, false);
            break;
        case 7:
            cOVStateManager_mMiscData = 1;
            cOVStateManager_triggerOverlay(kOVSTATE_TOPTIMES);
            break;
        case 8:
            if (PC_HOOK_HANDLED(net_results_leave, cOVStateManager_mMiscData)) // PC: online, to the menus (pc/net)
                break;
            SSXApp->BE->getInterface(7);
            if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
                if (cGameComm_mGameComm != 0) {
                    cGameComm_mGameComm->localDisconnected(false);
                }
                SSXApp->Game->exit(0);
            } else {
                cOVStateManager_triggerOverlay(kOVSTATE_QUIT);
            }
            break;
        }
        break;
    case kOVSTATE_TOPTIMES:
        if (cOVStateManager_mMiscData == kOVSTATE_SAVEOPTIONS) {
            cOVStateManager_triggerOverlay(kOVSTATE_SAVEOPTIONS);
        } else {
            cBERewardInterface* rewardIface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
            if (rewardIface->getTotalNumUserAwards() > 0 || rewardIface->mLastEventCashReward != 0) {
                cOVStateManager_triggerOverlay(kOVSTATE_REWARDS);
            } else {
                cOVStateManager_triggerOverlay(cOVStateManager_getResultsOverlay(kind, type));
            }
        }
        break;
    case kOVSTATE_REWARDS:
        cOVStateManager_triggerOverlay(cOVStateManager_getResultsOverlay(kind, type));
        break;
    case kOVSTATE_HEAT_PREEVENT:
    case kOVSTATE_FREESTYLE_PREEVENT:
    case kOVSTATE_CHALLENGE_PREEVENT:
    case kOVSTATE_MULTI_PREEVENT:
        cOVStateManager_mStatus = kOVSTATUS_EXIT;
        break;
    case kOVSTATE_PEAKCHAL_RESULTS:
        switch (cOVStateManager_mMiscData) {
        case 2:
            SSXApp->Game->Replay->stopAutoReplay();
            cOVStateManager_mStatus = kOVSTATUS_GOTOMAP;
            break;
        case 5:
            cOVStateManager_mIsPauseDialog = 0;
            cOVStateManager_triggerOverlay(kOVSTATE_RESTART);
            break;
        case 8:
            cOVStateManager_triggerOverlay(kOVSTATE_QUIT);
            break;
        }
        break;
    case kOVSTATE_TOURNAMENT_STANDINGS:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_update);
#ifdef SKIP_ASM
/**
 * Per-frame overlay manager step: carries out the pending overlay action in cOVStateManager_mStatus.
 *
 * kOVSTATUS_GOTONEXT goes to the next overlay (cOVStateManager_gotoNextOverlay); kOVSTATUS_EXIT stops the auto
 * replay, flags the current game state to continue and, in an online race's pre-event state (kOVSTATE_HEAT_PREEVENT),
 * purges the UI states (cUIStateStack::purgeNormalStates); kOVSTATUS_PURGENORMAL removes the PDA template and purges
 * the UI states; kOVSTATUS_GOTOMAP sets game state kGFSM_UserSelect via cGame_setState. Each case clears mStatus first.
 */
extern "C" void cOVStateManager_update(void)
{
    cUIEngine* mgr = ((SSXApp)->Game)->UI;
    cOVState* st = 0;
    if ((char*)&mgr->mStateStack) {
        st = (cOVState*)((char *)mgr->mStateStack.getCurrentState());
    }
    switch (cOVStateManager_mStatus) {
    case kOVSTATUS_IDLE:
        break;
    case kOVSTATUS_GOTONEXT:
        cOVStateManager_gotoNextOverlay();
        break;
    case kOVSTATUS_EXIT:
        cOVStateManager_mStatus = kOVSTATUS_IDLE;
        SSXApp->Game->Replay->stopAutoReplay();
        (((SSXApp)->Game)->mCurrentState)->mOverlayDone = 1;
        if (((char*)st) != 0 && ((SSXApp)->Game)->mCurrentStateID == kGFSM_PreEvent) {
            if (st->mOVID == kOVSTATE_HEAT_PREEVENT) {
                (SSXApp)->BE->getInterface(7);
                if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
                    mgr->mStateStack.purgeNormalStates();
                }
            }
        }
        break;
    case kOVSTATUS_PURGENORMAL:
        cOVStateManager_mStatus = kOVSTATUS_IDLE;
        cOVStateManager_removePDATemplate();
        ((SSXApp)->Game)->UI->mStateStack.purgeNormalStates();
        break;
    case kOVSTATUS_GOTOMAP:
        cOVStateManager_mStatus = kOVSTATUS_IDLE;
        (SSXApp)->Game->setState(kGFSM_UserSelect, 2, 0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_addPDATemplate);
#ifdef SKIP_ASM
/**
 * Pushes the PDA template state ("PDATemplate") onto the game UI's stack, once; the instance is kept in
 * cOVStateManager_mpPDATemplate.
 */
extern "C" void cOVStateManager_addPDATemplate(void)
{
    if (cOVStateManager_mpPDATemplate == 0) {
        cUIEngine* mgr = SSXApp->Game->UI;
#if RETAIL_VTABLES
        cPDATemplate* pdaTemplate = (cPDATemplate*)cMemMan_alloc(72, "PDATemplate", 0x100, 0);
        cUIState_cUIState(pdaTemplate, mgr);
        VPTR_OF(cListNode, pdaTemplate) = (void**)cPDATemplate_vtbl;
#else
        cPDATemplate* pdaTemplate = new ("PDATemplate", 0x100, 0) cPDATemplate(mgr);
#endif /* RETAIL_VTABLES */
        cOVStateManager_mpPDATemplate = pdaTemplate;
        mgr->mStateStack.pushExplicit(pdaTemplate);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_removePDATemplate);
#ifdef SKIP_ASM
/**
 * Removes and deletes the overlay manager's PDA template, if there is one.
 *
 * Unlinks cOVStateManager_mpPDATemplate from its list and deletes it through its virtual destructor; the pointer
 * is cleared either way.
 */
extern "C" void cOVStateManager_removePDATemplate(void)
{
    if (cOVStateManager_mpPDATemplate != 0) {
        ((cListNode*)cOVStateManager_mpPDATemplate)->removeFromList();
        delete (cPDATemplate*)cOVStateManager_mpPDATemplate;
    }
    cOVStateManager_mpPDATemplate = 0;
}
#endif
