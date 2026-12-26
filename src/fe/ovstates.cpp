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
#include "util/string16.h"
#include "be/beintsavefile.h"
#include "fe/hudradar.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstatepreevent.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatetoptimes.h"
#include "fe/uitemplatemap.h"
#include "fe/ovstateautosave.h"
#include "fe/ovstateprofile.h"
#include "fe/ovstatesaveoptions.h"
#include "fe/ovstatesavereplay.h"
#ifdef SKIP_ASM
#include "ovstateeventresults.inl"
#endif

#ifdef SKIP_ASM
extern "C" void onDestroyScreen__8cOVState(cOVState* self);
#endif

//100%
INCLUDE_ASM("fe/ovstates", onCreateScreen__8cOVState);
#ifdef SKIP_ASM
// The HUD's messages (handleEvent) are in its class.
void cOVState::onCreateScreen()
{
    mRestoreCutSceneMode = 0;
    cGame* game = SSXApp->getGame();
    if (game != 0) {
        cCutSceneTransitionMan* cutSceneMan = game->getCutSceneTransitionman();
        int mode = cutSceneMan->mCurrentState;
        if (mode != cCutSceneTransitionMan::kRegularMode) {
            cutSceneMan->ForceToRegularMode();
            if (mode == cCutSceneTransitionMan::kCutSceneMode
                || mode == cCutSceneTransitionMan::kTransitionToCutSceneMode) {
                mRestoreCutSceneMode = 1;
            }
        }
    }
    cUIState* hud = getEngine()->mStateStack.findState(GetHashValue32("hud"));
    if (hud != 0) {
        hud->handleEvent(3, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onDestroyScreen__8cOVState);
#ifdef SKIP_ASM
void cOVState::onDestroyScreen()
{
    if (mRestoreCutSceneMode != 0) {
        cGame* game = SSXApp->getGame();
        if (game != 0) {
            game->getCutSceneTransitionman()->ForceToCutSceneMode();
            mRestoreCutSceneMode = 0;
        }
    }
    cUIState* hud = getEngine()->mStateStack.findState(GetHashValue32("hud"));
    if (hud != 0) {
        hud->handleEvent(4, 0);
    }
    if (mRemovePDA != 0) {
        cOVStateManager::removePDATemplate();
    }
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onUpdate_HandleIncomingChat__8cOVState);
#ifdef SKIP_ASM
// In a network game: a line from the opponent goes into the chat, in the help text's place. Answers whether there was
// one. (The buffer is one byte short of the size given, and readPacket does not look at the size.)
int cOVState::onUpdate_HandleIncomingChat()
{
    int bNewLine = 0;
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() != 0 && mpScreen != 0) {
        if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mConnected != 0) {
            if (cGameComm_mGameComm->getQueuedChat(mszChatBuff, sizeof(mszChatBuff) + 1)) {
                cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("helptext"));
                if (widget != 0)
                    widget->setVisible(0);
                widget = mpScreen->getObjectByHashName(GetHashValue32("helptexts"));
                if (widget != 0)
                    widget->setVisible(0);
                bNewLine = 1;
                cUITextScroll* chat = (cUITextScroll*)mpScreen->getObjectByHashName(GetHashValue32("textScrollChat"));
                unsigned short numLines = chat->mLineSize;
                unsigned short selectedIndex = chat->mSelectedIndex;
                unsigned short linesOffset = chat->mLinesOffset;
                int bEmpty = numLines == 0;
                cBXString line(cBENetworkInterface_networkOpt.strOpponentName);
                line.Concat(": ");
                line.Concat(mszChatBuff);
                chat->addAsciiString(line.Str);
                trimAndRestoreTextScroll(chat, 40, 4, numLines, selectedIndex, linesOffset, bEmpty, 1);
                chat->setVisible(1);
            }
        }
    }
    return bNewLine;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onWidgetEvent__8cOVStateP8cUIThingUi);
#ifdef SKIP_ASM
// The game's state hears of it too.
void cOVState::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    cGame* game = SSXApp->getGame();
    if (game != 0) {
        cGameState* state = game->getCurrentStateInstance();
        if (state != 0) {
            state->onWidgetEvent(pWidget, Event);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", triggerTextFade__8cOVStatePcT1);
#ifdef SKIP_ASM
void cOVState::triggerTextFade(char* objName, char* animName)
{
    cUIThing* object = mpScreen->getObjectByHashName(GetHashValue32(objName));
    if (object != 0) {
        cUIAnimation* animation = getEngine()->mAnimBank.getAnimationByHashName(GetHashValue32(animName));
        if (animation != 0) {
            object->playAnimation(animation, 3, 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", onCreateScreen__12cPDATemplate);
#ifdef SKIP_ASM
// The PDA behind the pause menu and the map. It shows a temperature: a degree colder every minute, from -10 to -24,
// then over again.
void cPDATemplate::onCreateScreen()
{
    enum { kTicksPerMinute = 3600 };
    mHashName = 41;
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("PDATemplate"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("bganim1"), 0);
    if (background != 0) {
        background->playFrame(0, 1);
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("temperature"));
    if (text != 0) {
        unsigned short* format = SSXApp->getFELocale()->getStringByHash(text->mStringID);
        if (format != 0) {
            unsigned short temperature[24];
            sprintf1(temperature, format, -10 - SSXApp->Tick / kTicksPerMinute % 15, 'C');
            text->setUnicodeString(temperature);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_getResultsOverlay);
#ifdef SKIP_ASM
tOVStateEnum cOVStateManager::getResultsOverlay(int currentGameEvent, int currentHeat)
{
    if (PC_HOOK_HANDLED(marathon_results, currentGameEvent)) // PC: an online Marathon run: every rider (pc/net)
        return kOVSTATE_FINAL_STANDINGS;
    if (currentGameEvent >= kGAMEEVENT_TIME_PEAK1 && currentGameEvent <= kGAMEEVENT_POINTS_PEAK3) {
        return kOVSTATE_PEAKCHAL_RESULTS;
    }
    if ((currentGameEvent >= kGAMEEVENT_RIVALTIME && currentGameEvent <= kGAMEEVENT_RIVALPOINTS)
        || currentGameEvent == kGAMEEVENT_RACE || currentHeat == cGameModeMan::kFinalHeat) {
        return kOVSTATE_FINAL_STANDINGS;
    }
    return kOVSTATE_HEAT_STANDINGS;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_gotoOverlay);
#ifdef SKIP_ASM
// (Through this inline g++ keeps the six tests below apart, as retail has them; written out, it makes one of them.)
static inline bool isEvent(int gameEvent, int which)
{
    return gameEvent == which;
}

// Opens the overlay of a game state: before the event, or after it. With none to show, the game goes on by itself.
void cOVStateManager::gotoOverlay(eGFState mode)
{
    if (SSXApp->getGame()->getReplay()->isPlayback())
        return;
    tOVStateEnum overlay = kOVSTATE_NULL;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int heat = SSXApp->getGameManager()->iHeatNum;
    int gameMode = newRace->getGameMode();
    int gamePath = newRace->getGamePath();
    int gameEvent = newRace->getGameEvent();
    switch (mode) {
    case kGFSM_PreEvent:
        mShowPeakPassOverlay = 0;
        if (cBESaveInterface::bDoReplay != 0) {
            overlay = kOVSTATE_REPLAY;
        } else if (gameMode == kGAMEMODE_FREERIDE) {
            mStatus = kOVSTATUS_EXIT;
        } else {
            mStatus = kOVSTATUS_IDLE;
            if (gameEvent == kGAMEEVENT_RACE) {
                overlay = kOVSTATE_HEAT_PREEVENT;
            } else if (gamePath == kGAMEPATH_MULTIPLAYER) {
                overlay = kOVSTATE_MULTI_PREEVENT;
            } else {
                if (gameEvent >= kGAMEEVENT_RIVALTIME && gameEvent <= kGAMEEVENT_POINTS_PEAK3)
                    overlay = kOVSTATE_CHALLENGE_PREEVENT;
                else
                    overlay = kOVSTATE_FREESTYLE_PREEVENT;
            }
        }
        break;
    case kGFSM_PostEvent: {
        // PC: a standalone free ride's results (pc/tracks/freeride.cpp)
        PC_HOOK(freeride_overlay, &gameMode, &gameEvent);
        cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
        if (gameMode == kGAMEMODE_FREERIDE) {
            mStatus = kOVSTATUS_GOTOMAP;
            return;
        }
        // A record first, then what was won, then the results.
        mStatus = kOVSTATUS_IDLE;
        cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
        cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        if (score->isNewTrackHighScore()) {
            // PC: an online race has no records screen, as the 2003 network game had none (pc/net/race.cpp)
            if (network->getIsNetworkGame() != 0 || PC_HOOK_HANDLED(net_results_records, gameEvent)) {
                overlay = getResultsOverlay(gameEvent, heat);
            } else {
                mMiscData = 0;
                overlay = kOVSTATE_TOPTIMES;
            }
        } else {
            if (reward->getTotalNumUserAwards() > 0 || reward->mLastEventCashReward != 0) {
                overlay = kOVSTATE_REWARDS;
            } else {
                overlay = getResultsOverlay(gameEvent, heat);
            }
        }
        // PC: an online career's event: this rider's awards (pc/ctm)
        PC_HOOK(career_rewards, gameEvent, heat, (int*)&overlay);
        // No replay behind a peak challenge's results.
        bool bReplay = !isEvent(gameEvent, kGAMEEVENT_TIME_PEAK1) && !isEvent(gameEvent, kGAMEEVENT_TIME_PEAK2)
                       && !isEvent(gameEvent, kGAMEEVENT_TIME_PEAK3) && !isEvent(gameEvent, kGAMEEVENT_POINTS_PEAK1)
                       && !isEvent(gameEvent, kGAMEEVENT_POINTS_PEAK2) && !isEvent(gameEvent, kGAMEEVENT_POINTS_PEAK3);
        if (bReplay)
            SSXApp->getGame()->getReplay()->startAutoReplay();
        if (network->getIsNetworkGame() != 0)
            cGameComm_mGameComm->mOverlayTimeout = 36000;
        break;
    }
    }
    if (overlay == kOVSTATE_NULL) {
        mStatus = kOVSTATUS_EXIT;
    } else {
        triggerOverlay(overlay);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerOverlay);
#ifdef SKIP_ASM
void cOVStateManager::triggerOverlay(tOVStateEnum id)
{
    cUIEngine* engine = SSXApp->getGame()->getUI();
    cUIState* overlay = 0;
    if (id == kOVSTATE_PAUSE_COMPETE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_COMPETE(engine, kOVSTATE_PAUSE_COMPETE);
    if (id == kOVSTATE_PAUSE_BIGCHAL)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_BIGCHAL(engine, kOVSTATE_PAUSE_BIGCHAL);
    if (id == kOVSTATE_PAUSE_FREERIDE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_FREERIDE(engine, kOVSTATE_PAUSE_FREERIDE);
    if (id == kOVSTATE_PAUSE_SPOKE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_SPOKE(engine, kOVSTATE_PAUSE_SPOKE);
    if (id == kOVSTATE_PAUSE_QUICKPLAY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_QUICKPLAY(engine, kOVSTATE_PAUSE_QUICKPLAY);
    if (id == kOVSTATE_PAUSE_ONLINE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE(engine, kOVSTATE_PAUSE_ONLINE);
    if (id == kOVSTATE_PAUSE_OPTIONS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_OPTIONS(engine, kOVSTATE_PAUSE_OPTIONS);
    if (id == kOVSTATE_HEAT_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_PREEVENT(engine, kOVSTATE_HEAT_PREEVENT);
    if (id == kOVSTATE_FREESTYLE_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_FREESTYLE_PREEVENT(engine, kOVSTATE_FREESTYLE_PREEVENT);
    if (id == kOVSTATE_HEAT_STANDINGS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_STANDINGS(engine, kOVSTATE_HEAT_STANDINGS);
    if (id == kOVSTATE_FINAL_STANDINGS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_FINAL_STANDINGS(engine, kOVSTATE_FINAL_STANDINGS);
    if (id == kOVSTATE_RACE_FINISHOV)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_RACE_FINISHOV(engine, kOVSTATE_RACE_FINISHOV);
    if (id == kOVSTATE_BASSSP_QUAL_FINISHOV)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_BASSSP_QUAL_FINISHOV(engine, kOVSTATE_BASSSP_QUAL_FINISHOV);
    if (id == kOVSTATE_EMPTY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_EMPTY(engine, kOVSTATE_EMPTY);
    if (id == kOVSTATE_TOPTIMES)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_TOPTIMES(engine, kOVSTATE_TOPTIMES);
    if (id == kOVSTATE_REWARDS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_REWARDS(engine, kOVSTATE_REWARDS);
    if (id == kOVSTATE_REPLAY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_REPLAY(engine, kOVSTATE_REPLAY);
    if (id == kOVSTATE_SAVEREPLAY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_SAVEREPLAY(engine, kOVSTATE_SAVEREPLAY);
    if (id == kOVSTATE_SAVEOPTIONS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_SAVEOPTIONS(engine, kOVSTATE_SAVEOPTIONS);
    if (id == kOVSTATE_CHALLENGE_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_CHALLENGE_PREEVENT(engine, kOVSTATE_CHALLENGE_PREEVENT);
    if (id == kOVSTATE_MULTI_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_MULTI_PREEVENT(engine, kOVSTATE_MULTI_PREEVENT);
    if (id == kOVSTATE_PEAKCHAL_RESULTS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PEAKCHAL_RESULTS(engine, kOVSTATE_PEAKCHAL_RESULTS);
    if (id == kOVSTATE_RESTART)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_RESTART(engine, kOVSTATE_RESTART);
    if (id == kOVSTATE_QUIT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_QUIT(engine, kOVSTATE_QUIT);
    if (id == kOVSTATE_RESTARTCHALLENGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_RESTARTCHALLENGE(engine, kOVSTATE_RESTARTCHALLENGE);
    if (id == kOVSTATE_QUITCHALLENGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_QUITCHALLENGE(engine, kOVSTATE_QUITCHALLENGE);
    if (id == kOVSTATE_QUITCOMPETITION)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_QUITCOMPETITION(engine, kOVSTATE_QUITCOMPETITION);
    if (id == kOVSTATE_GIVEUP)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_GIVEUP(engine, kOVSTATE_GIVEUP);
    if (id == kOVSTATE_BIGCHALLENGE_START)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_START(engine, kOVSTATE_BIGCHALLENGE_START);
    if (id == kOVSTATE_BIGCHALLENGE_FAIL)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_FAIL(engine, kOVSTATE_BIGCHALLENGE_FAIL);
    if (id == kOVSTATE_ENTERLODGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_ENTERLODGE(engine, kOVSTATE_ENTERLODGE);
    if (id == kOVSTATE_MAP)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_MAP(engine, kOVSTATE_MAP);
    if (id == kOVSTATE_TRANSPORT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_TRANSPORT(engine, kOVSTATE_TRANSPORT);
    if (id == kOVSTATE_MESSAGECENTER)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_MESSAGECENTER(engine, kOVSTATE_MESSAGECENTER);
    if (id == kOVSTATE_TOURNAMENT_STANDINGS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_TOURNAMENT_STANDINGS(engine, kOVSTATE_TOURNAMENT_STANDINGS);
    if (id == kOVSTATE_PROFILE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PROFILE(engine, kOVSTATE_PROFILE, 42);
    if (id == kOVSTATE_AUTOSAVE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_AUTOSAVE(engine, kOVSTATE_AUTOSAVE);
    if (id == kOVSTATE_SAVEPROMPT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_SAVEPROMPT(engine, kOVSTATE_SAVEPROMPT);
    if (id == kOVSTATE_PAUSE_ONLINE_ERROR)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE_ERROR(engine, kOVSTATE_PAUSE_ONLINE_ERROR);
    if (id == kOVSTATE_PRIVATEMESSAGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PRIVATEMESSAGE(engine, kOVSTATE_PRIVATEMESSAGE);
    overlay->mAttrBits.mMode = cUIState::kPENDINGNEXT;
    engine->mStateStack.pushSpecial(overlay, false, false);
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerPopup);
#ifdef SKIP_ASM
// The same as a popup over the current state. (Nothing calls it.)
void cOVStateManager::triggerPopup(tOVStateEnum id)
{
    cUIState* overlay = 0;
    cUIEngine* engine = SSXApp->getGame()->getUI();
    cUIState* parent = engine->mStateStack.getCurrentState();
    if (id == kOVSTATE_PAUSE_COMPETE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_COMPETE(engine, kOVSTATE_PAUSE_COMPETE);
    if (id == kOVSTATE_PAUSE_BIGCHAL)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_BIGCHAL(engine, kOVSTATE_PAUSE_BIGCHAL);
    if (id == kOVSTATE_PAUSE_FREERIDE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_FREERIDE(engine, kOVSTATE_PAUSE_FREERIDE);
    if (id == kOVSTATE_PAUSE_SPOKE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_SPOKE(engine, kOVSTATE_PAUSE_SPOKE);
    if (id == kOVSTATE_PAUSE_QUICKPLAY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_QUICKPLAY(engine, kOVSTATE_PAUSE_QUICKPLAY);
    if (id == kOVSTATE_PAUSE_ONLINE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE(engine, kOVSTATE_PAUSE_ONLINE);
    if (id == kOVSTATE_PAUSE_OPTIONS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_OPTIONS(engine, kOVSTATE_PAUSE_OPTIONS);
    if (id == kOVSTATE_HEAT_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_PREEVENT(engine, kOVSTATE_HEAT_PREEVENT);
    if (id == kOVSTATE_FREESTYLE_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_FREESTYLE_PREEVENT(engine, kOVSTATE_FREESTYLE_PREEVENT);
    if (id == kOVSTATE_HEAT_STANDINGS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_HEAT_STANDINGS(engine, kOVSTATE_HEAT_STANDINGS);
    if (id == kOVSTATE_FINAL_STANDINGS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_FINAL_STANDINGS(engine, kOVSTATE_FINAL_STANDINGS);
    if (id == kOVSTATE_RACE_FINISHOV)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_RACE_FINISHOV(engine, kOVSTATE_RACE_FINISHOV);
    if (id == kOVSTATE_BASSSP_QUAL_FINISHOV)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_BASSSP_QUAL_FINISHOV(engine, kOVSTATE_BASSSP_QUAL_FINISHOV);
    if (id == kOVSTATE_EMPTY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_EMPTY(engine, kOVSTATE_EMPTY);
    if (id == kOVSTATE_TOPTIMES)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_TOPTIMES(engine, kOVSTATE_TOPTIMES);
    if (id == kOVSTATE_REWARDS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_REWARDS(engine, kOVSTATE_REWARDS);
    if (id == kOVSTATE_REPLAY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_REPLAY(engine, kOVSTATE_REPLAY);
    if (id == kOVSTATE_SAVEREPLAY)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_SAVEREPLAY(engine, kOVSTATE_SAVEREPLAY);
    if (id == kOVSTATE_SAVEOPTIONS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_SAVEOPTIONS(engine, kOVSTATE_SAVEOPTIONS);
    if (id == kOVSTATE_CHALLENGE_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_CHALLENGE_PREEVENT(engine, kOVSTATE_CHALLENGE_PREEVENT);
    if (id == kOVSTATE_MULTI_PREEVENT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_MULTI_PREEVENT(engine, kOVSTATE_MULTI_PREEVENT);
    if (id == kOVSTATE_PEAKCHAL_RESULTS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PEAKCHAL_RESULTS(engine, kOVSTATE_PEAKCHAL_RESULTS);
    if (id == kOVSTATE_RESTART)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_RESTART(engine, kOVSTATE_RESTART);
    if (id == kOVSTATE_QUIT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_QUIT(engine, kOVSTATE_QUIT);
    if (id == kOVSTATE_RESTARTCHALLENGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_RESTARTCHALLENGE(engine, kOVSTATE_RESTARTCHALLENGE);
    if (id == kOVSTATE_QUITCHALLENGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_QUITCHALLENGE(engine, kOVSTATE_QUITCHALLENGE);
    if (id == kOVSTATE_QUITCOMPETITION)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_QUITCOMPETITION(engine, kOVSTATE_QUITCOMPETITION);
    if (id == kOVSTATE_GIVEUP)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_GIVEUP(engine, kOVSTATE_GIVEUP);
    if (id == kOVSTATE_BIGCHALLENGE_START)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_START(engine, kOVSTATE_BIGCHALLENGE_START);
    if (id == kOVSTATE_BIGCHALLENGE_FAIL)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_BIGCHALLENGE_FAIL(engine, kOVSTATE_BIGCHALLENGE_FAIL);
    if (id == kOVSTATE_ENTERLODGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_ENTERLODGE(engine, kOVSTATE_ENTERLODGE);
    if (id == kOVSTATE_MAP)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_MAP(engine, kOVSTATE_MAP);
    if (id == kOVSTATE_TRANSPORT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_TRANSPORT(engine, kOVSTATE_TRANSPORT);
    if (id == kOVSTATE_MESSAGECENTER)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_MESSAGECENTER(engine, kOVSTATE_MESSAGECENTER);
    if (id == kOVSTATE_TOURNAMENT_STANDINGS)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_TOURNAMENT_STANDINGS(engine, kOVSTATE_TOURNAMENT_STANDINGS);
    if (id == kOVSTATE_PROFILE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PROFILE(engine, kOVSTATE_PROFILE, 42);
    if (id == kOVSTATE_AUTOSAVE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_AUTOSAVE(engine, kOVSTATE_AUTOSAVE);
    if (id == kOVSTATE_SAVEPROMPT)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_SAVEPROMPT(engine, kOVSTATE_SAVEPROMPT);
    if (id == kOVSTATE_PAUSE_ONLINE_ERROR)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PAUSE_ONLINE_ERROR(engine, kOVSTATE_PAUSE_ONLINE_ERROR);
    if (id == kOVSTATE_PRIVATEMESSAGE)
        overlay = new ("cOVStateOverlay", 0, 0) cOVState_PRIVATEMESSAGE(engine, kOVSTATE_PRIVATEMESSAGE);
    overlay->mpParentState = parent;
    engine->mStateStack.pushPopup(overlay);
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerPauseMenu);
#ifdef SKIP_ASM
// The pause menu that fits: online, a mission, an event of the career, between two sections, free ride, else a quick
// event.
void cOVStateManager::triggerPauseMenu()
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() != 0) {
        if (cGameComm_mGameComm != 0) {
            if (SSXApp->getGame() != 0 && SSXApp->getGame()->getControllerUnplugged() != 0) {
                cGameComm_mGameComm->sendUnplugCmd();
            }
            cGameComm_mGameComm->sendPauseCmd(true);
            cGameComm_mGameComm->mPauseTimeout = 3600;
            cGameComm_mGameComm->mOverlayTimeout = 1800;
        }
        triggerOverlay(kOVSTATE_PAUSE_ONLINE);
    } else if (cWScriptMan::TheWScriptMan->isLocalMissionActive() != 0) {
        triggerOverlay(kOVSTATE_PAUSE_BIGCHAL);
    } else if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT && !newRace->isGameMode(kGAMEMODE_FREERIDE)) {
        triggerOverlay(kOVSTATE_PAUSE_COMPETE);
    } else if (SSXApp->getGame()->getCurrentState() == kGFSM_SectionLoad) {
        triggerOverlay(kOVSTATE_PAUSE_SPOKE);
    } else if (newRace->getGameMode() == kGAMEMODE_FREERIDE) {
        triggerOverlay(kOVSTATE_PAUSE_FREERIDE);
    } else {
        triggerOverlay(kOVSTATE_PAUSE_QUICKPLAY);
    }
    cOVTemplate_PauseMenu::mSelectedMenuIndex = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_replayOverlayActive);
#ifdef SKIP_ASM
bool cOVStateManager::replayOverlayActive()
{
    return SSXApp->getGame()->getUI()->mStateStack.findState(GetHashValue32("64replay")) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_pauseOverlayActive);
#ifdef SKIP_ASM
bool cOVStateManager::pauseOverlayActive()
{
    return SSXApp->getGame()->getUI()->mStateStack.findState(GetHashValue32("cOVTemplate_PauseMenu")) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_allowPauseMenu);
#ifdef SKIP_ASM
int cOVStateManager::allowPauseMenu()
{
    cUIEngine* engine = SSXApp->getGame()->getUI();
    if (!pauseOverlayActive()) {
        cOVState* state = (cOVState*)engine->mStateStack.getCurrentState();
        if (state != 0) {
            if (state->mAttrState & 1) {      // (a popup)
                return 0;
            }
            return state->allowPauseMenu();
        }
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_triggerFinishOverlay);
#ifdef SKIP_ASM
void cOVStateManager::triggerFinishOverlay()
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int gameMode = newRace->getGameMode();
    int gamePath = newRace->getGamePath();
    PC_HOOK(freeride_overlay, &gameMode, (int*)0); // PC: a standalone free ride's finish (pc/tracks/freeride.cpp)
    if (gameMode == kGAMEMODE_RACE || gamePath == kGAMEPATH_MULTIPLAYER) {
        triggerOverlay(kOVSTATE_RACE_FINISHOV);
    } else if ((gameMode >= kGAMEMODE_SLOPESTYLE && gameMode <= kGAMEMODE_HALFPIPE)
               || gameMode == kGAMEMODE_PNTSCHALLENGE) {
        triggerOverlay(kOVSTATE_BASSSP_QUAL_FINISHOV);
    } else if (gameMode == kGAMEMODE_FREERIDE) {
        mStatus = kOVSTATUS_EXIT;
    } else {
        triggerOverlay(kOVSTATE_RACE_FINISHOV);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_gotoNextOverlay);
#ifdef SKIP_ASM
// What follows the overlay that just closed: records, then rewards, then the results, whose buttons say what comes
// next (mMiscData). (From peak3project's fork.)
void cOVStateManager::gotoNextOverlay()
{
    mStatus = kOVSTATUS_IDLE;
    cOVState* overlay = (cOVState*)SSXApp->getGame()->getUI()->mStateStack.getCurrentState();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int gameEvent = newRace->getGameEvent();
    int heat = SSXApp->getGameManager()->iHeatNum;
    switch (overlay->mOVID) {
    case kOVSTATE_HEAT_STANDINGS:
    case kOVSTATE_FINAL_STANDINGS:
        switch (mMiscData) {
        case cOVState::kOPTION_NEXTEVENT:
            SSXApp->getGame()->getReplay()->stopAutoReplay();
            cUITemplate_MAP::mMapStyle = 1;
            triggerOverlay(kOVSTATE_TRANSPORT);
            break;
        case cOVState::kOPTION_NEXTHEAT:
            SSXApp->getGame()->getReplay()->stopAutoReplay();
            SSXApp->getGame()->setState(kGFSM_NextHeat, 0, 1);
            break;
        case cOVState::kOPTION_GOTOMAP:
            SSXApp->getGame()->getReplay()->stopAutoReplay();
            mStatus = kOVSTATUS_GOTOMAP;
            break;
        case cOVState::kOPTION_TOURNAMENT:
            triggerOverlay(kOVSTATE_TOURNAMENT_STANDINGS);
            break;
        case cOVState::kOPTION_RESTART:
            mIsPauseDialog = 0;
            triggerOverlay(kOVSTATE_RESTART);
            break;
        case cOVState::kOPTION_REPLAY:
            SSXApp->getGame()->getReplay()->stopAutoReplay();
            triggerOverlay(kOVSTATE_REPLAY);
            SSXApp->getGame()->getReplay()->startReplay(0, false, false);
            break;
        case cOVState::kOPTION_RECORDS:
            mMiscData = 1;
            triggerOverlay(kOVSTATE_TOPTIMES);
            break;
        case cOVState::kOPTION_QUIT: {
            if (PC_HOOK_HANDLED(net_results_leave, mMiscData)) // PC: online, to the menus (pc/net)
                break;
            cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
            if (network->getIsNetworkGame() != 0) {
                if (cGameComm_mGameComm != 0) {
                    cGameComm_mGameComm->localDisconnected(false);
                }
                SSXApp->getGame()->exit(0);
            } else {
                triggerOverlay(kOVSTATE_QUIT);
            }
            break;
        }
        }
        break;
    case kOVSTATE_TOPTIMES:
        if (mMiscData == kOVSTATE_SAVEOPTIONS) {
            triggerOverlay(kOVSTATE_SAVEOPTIONS);
        } else {
            cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
            if (reward->getTotalNumUserAwards() > 0 || reward->mLastEventCashReward != 0) {
                triggerOverlay(kOVSTATE_REWARDS);
            } else {
                triggerOverlay(getResultsOverlay(gameEvent, heat));
            }
        }
        break;
    case kOVSTATE_REWARDS:
        triggerOverlay(getResultsOverlay(gameEvent, heat));
        break;
    case kOVSTATE_HEAT_PREEVENT:
    case kOVSTATE_FREESTYLE_PREEVENT:
    case kOVSTATE_CHALLENGE_PREEVENT:
    case kOVSTATE_MULTI_PREEVENT:
        mStatus = kOVSTATUS_EXIT;
        break;
    case kOVSTATE_PEAKCHAL_RESULTS:
        switch (mMiscData) {
        case cOVState::kOPTION_GOTOMAP:
            SSXApp->getGame()->getReplay()->stopAutoReplay();
            mStatus = kOVSTATUS_GOTOMAP;
            break;
        case cOVState::kOPTION_RESTART:
            mIsPauseDialog = 0;
            triggerOverlay(kOVSTATE_RESTART);
            break;
        case cOVState::kOPTION_QUIT:
            triggerOverlay(kOVSTATE_QUIT);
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
// Once a frame: does what an overlay has asked for (mStatus).
void cOVStateManager::update()
{
    cUIEngine* engine = SSXApp->getGame()->getUI();
    cOVState* overlay = 0;
    if (&engine->mStateStack) {     // (always so; retail tests it)
        overlay = (cOVState*)engine->mStateStack.getCurrentState();
    }
    switch (mStatus) {
    case kOVSTATUS_IDLE:
        break;
    case kOVSTATUS_GOTONEXT:
        gotoNextOverlay();
        break;
    case kOVSTATUS_EXIT:
        mStatus = kOVSTATUS_IDLE;
        SSXApp->getGame()->getReplay()->stopAutoReplay();
        SSXApp->getGame()->getCurrentStateInstance()->mOverlayDone = 1;
        if (overlay != 0 && SSXApp->getGame()->getCurrentState() == kGFSM_PreEvent) {
            if (overlay->mOVID == kOVSTATE_HEAT_PREEVENT) {
                cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
                if (network->getIsNetworkGame() != 0) {
                    engine->mStateStack.purgeNormalStates();
                }
            }
        }
        break;
    case kOVSTATUS_PURGENORMAL:
        mStatus = kOVSTATUS_IDLE;
        removePDATemplate();
        SSXApp->getGame()->getUI()->mStateStack.purgeNormalStates();
        break;
    case kOVSTATUS_GOTOMAP:
        mStatus = kOVSTATUS_IDLE;
        SSXApp->getGame()->setState(kGFSM_UserSelect, 2, 0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_addPDATemplate);
#ifdef SKIP_ASM
void cOVStateManager::addPDATemplate()
{
    if (mpPDATemplate == 0) {
        cUIEngine* engine = SSXApp->getGame()->getUI();
        mpPDATemplate = new ("PDATemplate", 0x100, 0) cPDATemplate(engine);
        engine->mStateStack.pushExplicit(mpPDATemplate);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstates", cOVStateManager_removePDATemplate);
#ifdef SKIP_ASM
void cOVStateManager::removePDATemplate()
{
    if (mpPDATemplate != 0) {
        mpPDATemplate->removeFromList();
        delete mpPDATemplate;
    }
    mpPDATemplate = 0;
}
#endif
