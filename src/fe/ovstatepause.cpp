#include "common.h"
#include "ui/uithing.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uimenu.h"
#include "ui/uitext.h"
#include "ui/uislider.h"
#include "ui/uilistbox.h"
#include "ui/uipair.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintnetwork.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "fe/ovstate.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstates.h"
#include "fe/ovstateprofile.h"
#include "fe/uitemplatemap.h"
#include "fe/messagecenter.h"
#include "fe/festate.h"
#include "fe/festateaudiooptions.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/pausestate.h"
#include "main/ssxapp.h"
#include "main/all_in_one_main.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "online/gamecomm.h"
#include "online/lobbyman.h"
#include "online/voipman.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "util/locale.h"
#include "util/string16.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "libc.h"
#include "pc_hook.h"

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__21cOVTemplate_PauseMenu);
#ifdef SKIP_ASM
// Labels the rows with the menu's options (the subclass has set them), says which may be chosen and silences the
// game. (From peak3project's fork.)
void cOVTemplate_PauseMenu::onCreateScreen()
{
    char name[2];
    setHashName(GetHashValue32("cOVTemplate_PauseMenu"));
    mpPauseScreen = getEngine()->addScreenByHashName(this, GetHashValue32("31paus_freeride"), 0);
    if (mpPauseScreen != 0) {
        mpPauseScreen->playFrame(0, 0);
    }
    cOVStateManager::addPDATemplate();
    cOVState::onCreateScreen();
    // PC: an imported track's pause menu has no Transport or Map (pc/tracks)
    PC_HOOK(track_pause_menu, mPauseMenuOptions, &mPauseMenuNumOptions);
    // PC: online, the 2003 network game's rows: Return, Options, Quit (pc/net/pause.cpp)
    PC_HOOK(pause_menu, mPauseMenuOptions, &mPauseMenuNumOptions);
    memset(name, 0, sizeof(name));
    for (int i = 0; i < kMaxRows; i++) {
        name[0] = '0' + i;
        cUIText* row = (cUIText*)mpPauseScreen->getObjectByHashName(GetHashValue32(name));
        if (row != 0) {
            if (i < mPauseMenuNumOptions) {
                int textID = GetHashValue32(gPauseMenuTexts[mPauseMenuOptions[i]]);
                cUILocaleInterface* locale = getEngine()->mpLocaleInterface;
                if (locale->getStringByHash(textID) != 0) {
                    row->setUnicodeStringByID(textID);
                } else {
                    row->setAsciiString(gPauseMenuTexts[mPauseMenuOptions[i]]);
                }
                row->setMiscData(mPauseMenuOptions[i]);
            } else {
                row->setVisible(0);
                row->setStatic(1);
            }
        }
    }
    // PC: online, the private lobby's host's End match row (pc/net/pause.cpp)
    PC_HOOK(pause_menu_text, mpPauseScreen, mPauseMenuOptions, mPauseMenuNumOptions);
    mMoveIcons = 1;
    mNewMailAlphaDiff = 0.05f;
    mNewMailAlpha = 0.0f;
    mScreenExiting = 0;

    for (int i = 0; i < kPAUSE_NUM; i++) {
        mPauseOptionUnlocked[i] = 1;
    }
    if (SSXApp->getGame()->getCurrentState() == kGFSM_SectionLoad) {
        mPauseOptionUnlocked[kPAUSE_GIVEUP] = 0;
    }
    // While the game itself has to stay paused, only Return can be chosen.
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() == 0) {
        if (SSXApp->getGame()->canUserActivatePauseMenu() == 0 || SSXApp->getGame()->getControllerUnplugged() != 0) {
            for (int i = 0; i < kPAUSE_NUM; i++) {
                mPauseOptionUnlocked[i] = 0;
                if (i == kPAUSE_RETURN) {
                    mPauseOptionUnlocked[i] = 1;
                }
            }
        }
    }
    cUIMenu* menu = (cUIMenu*)mpPauseScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (menu != 0) {
        menu->setSelectedByIndex(mSelectedMenuIndex);
    }
    if (!PC_HOOK_HANDLED(pause_live, SSXApp->Game)) // PC: online, the race's sound plays on (pc/net/pause.cpp)
        cAudioInterface::bxAudio()->PauseAudio();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onGainTransition__21cOVTemplate_PauseMenub);
#ifdef SKIP_ASM
// Lays out the icons beside the rows, once: only those of this menu's options.
bool cOVTemplate_PauseMenu::onGainTransition(bool)
{
    char name[64];
    if (mMoveIcons != 0) {
        mMoveIcons = 0;
        for (int i = 0; i < kPAUSE_NUM; i++) {
            sprintf(name, "%s group", gMenuItemIcons[i]);
            cUIThing* icon = mpPauseScreen->getObjectByHashName(GetHashValue32(name));
            if (icon != 0) {
                icon->setVisible(0);
            }
        }
        for (int i = 0; i < kMaxRows; i++) {
            if (i < mPauseMenuNumOptions) {
                sprintf(name, "%s group", gMenuItemIcons[mPauseMenuOptions[i]]);
                cUIThing* icon = mpPauseScreen->getObjectByHashName(GetHashValue32(name));
                if (icon != 0) {
                    icon->setVisible(1);
                    icon->setPosition(t3Vector(0.0f, i * 40.0f, 0.0f));
                }
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onGainFocus__21cOVTemplate_PauseMenuP8cUIState);
#ifdef SKIP_ASM
// Colours the rows again, as another overlay may have been over them.
void cOVTemplate_PauseMenu::onGainFocus(cUIState* pPrevState)
{
    char name[32];
    for (int i = 0; i < kMaxRows; i++) {
        sprintf(name, "%d", i);
        cUIThing* row = mpPauseScreen->getObjectByHashName(GetHashValue32(name));
        if (i >= mPauseMenuNumOptions) {
            break;
        }
        if (row != 0) {
            if (i == mSelectedMenuIndex) {
                if (mPauseOptionUnlocked[mPauseMenuOptions[i]] != 0) {
                    row->setColour(selectedColour);
                } else {
                    row->setColour(selectedLockedColour);
                }
            } else {
                if (mPauseOptionUnlocked[mPauseMenuOptions[i]] != 0) {
                    row->setColour(regularColour);
                } else {
                    row->setColour(lockedColour);
                }
            }
        }
    }
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onLoseFocus__21cOVTemplate_PauseMenuP8cUIState);
#ifdef SKIP_ASM
void cOVTemplate_PauseMenu::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onUpdate__21cOVTemplate_PauseMenu);
#ifdef SKIP_ASM
// The mail icon pulses while there are unread messages. In a network game the pause ends by itself when its time is up.
void cOVTemplate_PauseMenu::onUpdate()
{
    if ((mPauseMenuType == kOVSTATE_PAUSE_COMPETE || mPauseMenuType == kOVSTATE_PAUSE_BIGCHAL
         || mPauseMenuType == kOVSTATE_PAUSE_SPOKE)
        && countUnreadMessages() > 0) {
        mNewMailAlpha += mNewMailAlphaDiff;
        if (mNewMailAlpha >= 1.0f) {
            mNewMailAlpha = 1.0f;
            mNewMailAlphaDiff = -mNewMailAlphaDiff;
        } else if (mNewMailAlpha < 0.0f) {
            mNewMailAlpha = 0.0f;
            mNewMailAlphaDiff = -mNewMailAlphaDiff;
        }
        cUIThing* icon = mpPauseScreen->getObjectByHashName(GetHashValue32("NewMail"));
        if (icon != 0) {
            tARGB colour = icon->mColour;
            colour.A = mNewMailAlpha;
            icon->setColour(colour);
        }
    }
    cOVState::onUpdate();
    if (cGameComm_mGameComm != 0) {
        if (cGameComm_mGameComm->isTimeUp()) {
            cGameComm_mGameComm->sendPauseCmd(false);
            cGameComm_mGameComm->clearTimeouts();
            int exitFrame = mpPauseScreen->getFrameByLabel(GetHashValue32("trans_out"));
            mpPauseScreen->playFrame(exitFrame, 1);
            mScreenExiting = 1;
            cOVStateManager::removePDATemplate();
            getEngine()->mStateStack.pop(1);
            cPauseState::pop();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onDestroyScreen__21cOVTemplate_PauseMenu);
#ifdef SKIP_ASM
void cOVTemplate_PauseMenu::onDestroyScreen()
{
    mpThread = 0;
    cOVState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetMenu__21cOVTemplate_PauseMenuP7cUIMenuUiUi);
#ifdef SKIP_ASM
// The choice makes its own sound (onWidgetEvent).
int cOVTemplate_PauseMenu::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kONNEXT:
        return cUIMenu::kREPLY_NOTHING;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetEvent__21cOVTemplate_PauseMenuP8cUIThingUi);
#ifdef SKIP_ASM
// In a network game, tells the other side that the pause is over.
static inline void sendUnpause()
{
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->sendPauseCmd(false);
        cGameComm_mGameComm->clearTimeouts();
    }
}

// (From peak3project's fork.)
void cOVTemplate_PauseMenu::onWidgetEvent(cUIThing* pWidget, unsigned int event)
{
    if (pWidget == 0)
        return;
    switch (event) {
    case kONNEXT: {
        cUISoundInterface* sound = getEngine()->getSoundInterface();
        cUIMenu* menu = (cUIMenu*)mpPauseScreen->getObjectByHashName(GetHashValue32("Menu"));
        if (mPauseOptionUnlocked[pWidget->getMiscData()] == 0) {
            sound->playSound(cUISoundInterface::kMenuError);
            return;
        }
        sound->playSound(cUISoundInterface::kMenuSelect);
        mSelectedMenuIndex = menu->getSelectedIndex();
        int exitFrame = mpPauseScreen->getFrameByLabel(GetHashValue32("trans_out"));
        mpPauseScreen->playFrame(exitFrame, 1);
        mScreenExiting = 1;
        switch (pWidget->getMiscData()) {
        case kPAUSE_RETURN:
            sendUnpause();
            cOVStateManager::removePDATemplate();
            getEngine()->mStateStack.pop(1);
            cPauseState::pop();
            cAudioInterface::bxAudio()->ResumeAudio();
            break;
        case kPAUSE_RESTART:
            cOVStateManager::mIsPauseDialog = 1;
            cOVStateManager::triggerOverlay(kOVSTATE_RESTART);
            break;
        case kPAUSE_OPTIONS:
            cOVStateManager::triggerOverlay(kOVSTATE_PAUSE_OPTIONS);
            break;
        case kPAUSE_AUDIO: {
            cUIEngine* engine = SSXApp->getGame()->getUI();
            cUIState* nextState = new ("cFEStateAudioOptions", 0, 0) cFEStateAudioOptions(engine, 0, 0);
            nextState->mAttrBits.mMode = kPENDINGNEXT;
            engine->mStateStack.pushSpecial(nextState, false, false);
            break;
        }
        case kPAUSE_QUIT:
        case kPAUSE_QUITONLINE:
            if (PC_HOOK_HANDLED(pause_quit, pWidget->mMiscData)) // PC: online, leave as a drop (pc/net/pause.cpp)
                break;
            cOVStateManager::triggerOverlay(kOVSTATE_QUIT);
            break;
        case kPAUSE_GIVEUP:
            cOVStateManager::triggerOverlay(kOVSTATE_GIVEUP);
            break;
        case kPAUSE_RESTARTCHALLENGE:
            cOVStateManager::triggerOverlay(kOVSTATE_RESTARTCHALLENGE);
            break;
        case kPAUSE_QUITCHALLENGE:
            cOVStateManager::triggerOverlay(kOVSTATE_QUITCHALLENGE);
            break;
        case kPAUSE_QUITCOMPETITION:
            cOVStateManager::triggerOverlay(kOVSTATE_QUITCOMPETITION);
            break;
        case kPAUSE_SESSION:
            cOVStateManager::triggerOverlay(kOVSTATE_MAP);
            break;
        case kPAUSE_TRANSPORT:
            cUITemplate_MAP::mMapStyle = 2;
            cOVStateManager::triggerOverlay(kOVSTATE_TRANSPORT);
            break;
        case kPAUSE_MESSAGES:
            cOVStateManager::triggerOverlay(kOVSTATE_MESSAGECENTER);
            break;
        }
        break;
    }
    case kONPREV:
        sendUnpause();
        cOVStateManager::removePDATemplate();
        cPauseState::pop();
        getEngine()->mStateStack.pop(1);
        cAudioInterface::bxAudio()->ResumeAudio();
        break;
    case kONGAINFOCUS: {
        if (mScreenExiting == 0) {
            if (mPauseOptionUnlocked[pWidget->getMiscData()] != 0)
                pWidget->setColour(selectedColour);
            else
                pWidget->setColour(selectedLockedColour);
            if (mScreenExiting == 0)
                setPDAIconColor(pWidget->getMiscData(), true);
        }
        cUIText* help = (cUIText*)mpPauseScreen->getObjectByHashName(GetHashValue32("help0"));
        if (help != 0) {
            help->setUnicodeStringByID(GetHashValue32(gPauseMenuHelpTexts[pWidget->getMiscData()]));
            // PC: online, Quit's and End match's help lines say what they do (pc/net/pause.cpp)
            PC_HOOK(pause_menu_help, help, pWidget->mMiscData);
        }
        break;
    }
    case kONLOSEFOCUS:
        if (mScreenExiting != 0)
            return;
        if (mPauseOptionUnlocked[pWidget->getMiscData()] != 0)
            pWidget->setColour(regularColour);
        else
            pWidget->setColour(lockedColour);
        if (mScreenExiting == 0)
            setPDAIconColor(pWidget->getMiscData(), false);
        break;
    case kONSTART:
    case kONSELECT:
    case kONOPTION:
    case kONMISC:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onInputBegin__21cOVTemplate_PauseMenuP8cUIInput);
#ifdef SKIP_ASM
bool cOVTemplate_PauseMenu::onInputBegin(cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setPDAIconColor__21cOVTemplate_PauseMenuib);
#ifdef SKIP_ASM
// Plays the option's icon in when its row is selected; when it no longer is, the same thread plays it out.
void cOVTemplate_PauseMenu::setPDAIconColor(int type, bool focus)
{
    char name[64];
    if (focus) {
        sprintf(name, "%s_S", gMenuItemIcons[type]);
        unsigned short frame = mpPauseScreen->getFrameByLabel(GetHashValue32(name));
        if (frame != cUIScreen::kNoFrame && mpThread == 0) {
            mpThread = (cUIThread*)mpPauseScreen->playFrame(frame, 1);
        }
    } else {
        sprintf(name, "%s_R", gMenuItemIcons[type]);
        unsigned short frame = mpPauseScreen->getFrameByLabel(GetHashValue32(name));
        if (frame != cUIScreen::kNoFrame) {
            mpThread->setCurrentFrameNumber(frame);
            mpThread->setLastFrameNumber(cUIScreen::kNoFrame);
            mpThread = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__22cOVState_PAUSE_COMPETE);
#ifdef SKIP_ASM
void cOVState_PAUSE_COMPETE::onCreateScreen()
{
    mPauseMenuNumOptions = 6;
    for (int i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseCompeteMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_COMPETE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__22cOVState_PAUSE_BIGCHAL);
#ifdef SKIP_ASM
void cOVState_PAUSE_BIGCHAL::onCreateScreen()
{
    mPauseMenuNumOptions = 6;
    for (int i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseBigChallengeMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_BIGCHAL;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__23cOVState_PAUSE_FREERIDE);
#ifdef SKIP_ASM
void cOVState_PAUSE_FREERIDE::onCreateScreen()
{
    mPauseMenuNumOptions = 7;
    for (int i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseFreerideMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_FREERIDE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__20cOVState_PAUSE_SPOKE);
#ifdef SKIP_ASM
void cOVState_PAUSE_SPOKE::onCreateScreen()
{
    mPauseMenuNumOptions = 5;
    for (int i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseSpokeMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_SPOKE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__24cOVState_PAUSE_QUICKPLAY);
#ifdef SKIP_ASM
void cOVState_PAUSE_QUICKPLAY::onCreateScreen()
{
    mPauseMenuNumOptions = 5;
    for (int i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gQuickPlayMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_QUICKPLAY;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__21cOVState_PAUSE_ONLINE);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE::onCreateScreen()
{
    int* menu = gOnlinePauseMenu;
    mPauseMenuNumOptions = 3;
    if (SSXApp->getGame()->canUserActivatePauseMenu() == 0) {
        menu = gSystemInitiatedPauseMenu;
        mPauseMenuNumOptions = 2;
    }
    for (int i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = menu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_ONLINE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__22cOVState_PAUSE_OPTIONS);
#ifdef SKIP_ASM
enum { kNumVolumes = 12, kNumVoiceLevels = 10 };

// Gives every widget its setting, and the game's sound with it.
void cOVState_PAUSE_OPTIONS::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("37beoptions"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    unsigned char index;
    cUIListBox* hud = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("0lb"));
    if (hud != 0) {
        hud->addEntryByStringID(GetHashValue32("kT_CMNHUDFull"), (void*)0);
        hud->addEntryByStringID(GetHashValue32("kT_CMNHUDMinimal"), (void*)1);
        hud->addEntryByStringID(GetHashValue32("kT_CMNHUDNone"), (void*)2);
        if (hud->getEntryByData(options->getOptions().iHUDDetail, &index))
            hud->setCurrentEntryByIndex(index);
    }
    cUIListBox* camera1 = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("1lb"));
    if (camera1 != 0) {
        camera1->addEntryByStringID(GetHashValue32("kT_OVRCMNNear"), (void*)CAMERA_ALGORITHM_CHASE_DEFAULT_2);
        camera1->addEntryByStringID(GetHashValue32("kT_OVRCMNMid"), (void*)CAMERA_ALGORITHM_CHASE_DEFAULT_3);
        camera1->addEntryByStringID(GetHashValue32("kT_OVRCMNFar"), (void*)CAMERA_ALGORITHM_CHASE_DEFAULT_4);
        cCamera* view = SSXApp->getGame()->getViewMan()->getView(0);
        if (camera1->getEntryByData(view->ChaseController->LatestAlgoType, &index))
            camera1->setCurrentEntryByIndex(index);
        cUIText* label = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("camera select"));
        if (label != 0) {
            unsigned short text[0x140];
            unsigned short* format = SSXApp->getFELocale()->getString("kT_CMNCameraVar");
            if (format != 0) {
                sprintf1(text, format, 1);
                label->setUnicodeString(text);
            }
        }
    }
    cUIListBox* camera2 = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("2lb"));
    if (camera2 != 0) {
        camera2->addEntryByStringID(GetHashValue32("kT_OVRCMNNear"), (void*)CAMERA_ALGORITHM_CHASE_DEFAULT_2);
        camera2->addEntryByStringID(GetHashValue32("kT_OVRCMNMid"), (void*)CAMERA_ALGORITHM_CHASE_DEFAULT_3);
        camera2->addEntryByStringID(GetHashValue32("kT_OVRCMNFar"), (void*)CAMERA_ALGORITHM_CHASE_DEFAULT_4);
        cGameViewMan* viewMan = SSXApp->getGame()->getViewMan();
        if (viewMan->getNumView() >= 2) {
            cCamera* view = viewMan->getView(1);
            if (camera2->getEntryByData(view->ChaseController->LatestAlgoType, &index))
                camera2->setCurrentEntryByIndex(index);
        }
        cUIText* label = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("camera 2 select"));
        if (label != 0) {
            unsigned short text[0x140];
            unsigned short* format = SSXApp->getFELocale()->getString("kT_CMNCameraVar");
            if (format != 0) {
                sprintf1(text, format, 2);
                label->setUnicodeString(text);
            }
        }
    }
    cUISlider* musicVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("4sl"));
    if (musicVolume != 0) {
        musicVolume->setNumValues(kNumVolumes);
        musicVolume->setValue(options->getOptions().iRadioBigVolume);
        cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
    }
    cUISlider* sfxVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("5sl"));
    if (sfxVolume != 0) {
        sfxVolume->setNumValues(kNumVolumes);
        sfxVolume->setValue(options->getOptions().iSFXVolume);
        cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
    }
    cUISlider* speechVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("6sl"));
    if (speechVolume != 0) {
        speechVolume->setNumValues(kNumVolumes);
        speechVolume->setValue(options->getOptions().iCharVolume);
        cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
    }
    cUIListBox* djSpeech = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("7lb"));
    if (djSpeech != 0) {
        djSpeech->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
        djSpeech->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
        unsigned char index;
        if (djSpeech->getEntryByData(options->getOptions().iUseDJSpeech, &index))
            djSpeech->setCurrentEntryByIndex(index);
        cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
    }
    cUIListBox* arcadeSFX = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("8lb"));
    if (arcadeSFX != 0) {
        arcadeSFX->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
        arcadeSFX->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
        unsigned char index;
        if (arcadeSFX->getEntryByData(options->getOptions().iUseArcadeSFX, &index))
            arcadeSFX->setCurrentEntryByIndex(index);
        cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
    }

    // The headset's row, for a network game only.
    cUIThing* talkPair = mpScreen->getObjectByHashName(GetHashValue32("EATalkPair"));
    if (talkPair != 0) {
        talkPair->setVisible(0);
        talkPair->setStatic(1);
    }
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() != 0) {
        cUIThing* pair = mpScreen->getObjectByHashName(GetHashValue32("EATalkPair"));
        cUIThing* label = mpScreen->getObjectByHashName(GetHashValue32("EATalk"));
        cUISlider* voiceVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("EATalksl"));
        if (pair != 0 && label != 0 && voiceVolume != 0) {
            pair->setVisible(1);
            pair->setStatic(0);
            label->setVisible(1);
            label->setStatic(0);
            voiceVolume->setVisible(1);
            voiceVolume->setStatic(0);
            voiceVolume->setNumValues(kNumVoiceLevels);
            int level;
            int maxLevel;
            VoipMan->getVoiceLevel(&level, &maxLevel);
            voiceVolume->setValue(level / 10);
            if (level < 10) {
                VoipMan->turnVoiceOff();
            } else {
                VoipMan->turnVoiceOn();
            }
        }
    } else {
        cUIText* label = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EATalk"));
        if (label != 0) {
            label->setUseStaticColour(1);
            label->mStaticColour = gStaticColour;
            label->setStatic(1);
            label->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onPreRender2D__22cOVState_PAUSE_OPTIONS);
#ifdef SKIP_ASM
// Greys out what does not apply: the second camera without a second player here, saving outside free ride.
void cOVState_PAUSE_OPTIONS::onPreRender2D()
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() != 0 || !newRace->isGamePath(kGAMEPATH_MULTIPLAYER)) {
        cUIThing* pair = mpScreen->getObjectByHashName(GetHashValue32("2"));
        if (pair != 0) {
            pair->setStatic(1);
        }
        cUIThing* label = mpScreen->getObjectByHashName(GetHashValue32("camera 2 select"));
        if (label != 0) {
            DisableTextWidget(label);
        }
        cUIThing* listBox = mpScreen->getObjectByHashName(GetHashValue32("2lb"));
        if (listBox != 0) {
            DisableTextWidget(listBox);
        }
    }
    if (!newRace->isGameMode(kGAMEMODE_FREERIDE)) {
        cUIThing* save = mpScreen->getObjectByHashName(GetHashValue32("save"));
        if (save != 0) {
            DisableTextWidget(save);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetEvent__22cOVState_PAUSE_OPTIONSP8cUIThingUi);
#ifdef SKIP_ASM
// A changed setting takes effect at once.
void cOVState_PAUSE_OPTIONS::onWidgetEvent(cUIThing* pWidget, unsigned int event)
{
    if (pWidget == 0) {
        return;
    }
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONNEXT:
        if (pWidget->getHashName() == GetHashValue32("save")) {
            cUIEngine* engine = SSXApp->getGame()->getUI();
            cUIState* nextState = new ("Save Profile", 0x100, 0) cOVState_PROFILE(getEngine(), getCurrentCtrl(), 42);
            nextState->mAttrBits.mMode = kPENDINGNEXT;
            engine->mStateStack.pushSpecial(nextState, false, false);
        }
        break;
    case kONPREV:
        getEngine()->mStateStack.pop(1);
        break;
    case kONCHANGE:
        if (pWidget->getHashName() == GetHashValue32("0lb")) {
            cBEOptionInterface::mOption.iHUDDetail = ((cUIListBox*)pWidget)->getCurrentEntryIndex();
        } else if (pWidget->getHashName() == GetHashValue32("1lb")) {
            eCamAlgoType type = (eCamAlgoType)((cUIListBox*)pWidget)->getCurrentEntryData();
            SSXApp->getGame()->getViewMan()->getView(0)->ChaseController->switchCamera_UserChange(type);
        } else if (pWidget->getHashName() == GetHashValue32("2lb")) {
            eCamAlgoType type = (eCamAlgoType)((cUIListBox*)pWidget)->getCurrentEntryData();
            SSXApp->getGame()->getViewMan()->getView(1)->ChaseController->switchCamera_UserChange(type);
        } else if (pWidget->getHashName() == GetHashValue32("4sl")) {
            options->setRadioBigVolume(((cUISlider*)pWidget)->getValue());
            cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
        } else if (pWidget->getHashName() == GetHashValue32("5sl")) {
            options->setSFXVolume(((cUISlider*)pWidget)->getValue());
            cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
        } else if (pWidget->getHashName() == GetHashValue32("6sl")) {
            options->setCharacterVolume(((cUISlider*)pWidget)->getValue());
            cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
        } else if (pWidget->getHashName() == GetHashValue32("7lb")) {
            options->setUseDJSpeechSFX(((cUIListBox*)pWidget)->getCurrentEntryData() != 0);
            cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
        } else if (pWidget->getHashName() == GetHashValue32("8lb")) {
            options->setUseArcadeSFX(((cUIListBox*)pWidget)->getCurrentEntryData() != 0);
            cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
        }
        cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
        if (network->getIsNetworkGame() != 0 && pWidget->getHashName() == GetHashValue32("EATalksl")) {
            int level;
            int maxLevel;
            VoipMan->getVoiceLevel(&level, &maxLevel);
            level = ((cUISlider*)pWidget)->getValue() * 10;
            VoipMan->setVoiceLevel(level, maxLevel);
            if (level < 10) {
                VoipMan->turnVoiceOff();
            } else {
                VoipMan->turnVoiceOn();
            }
        }
        options->submit();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onUpdate__22cOVState_PAUSE_OPTIONS);
#ifdef SKIP_ASM
// In a network game the pause ends by itself when its time is up.
void cOVState_PAUSE_OPTIONS::onUpdate()
{
    cOVState::onUpdate();
    if (cGameComm_mGameComm != 0) {
        if (cGameComm_mGameComm->isTimeUp()) {
            int exitFrame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
            if (exitFrame != cUIScreen::kNoFrame) {
                mpScreen->playFrame(exitFrame, 1);
            }
            getEngine()->mStateStack.pop(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetMenu__22cOVState_PAUSE_OPTIONSP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_PAUSE_OPTIONS::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int index)
{
    switch (event) {
    case cUIMenu::kONNEXT:
        if (((cUIThing*)menu->mList.getByIndex(index))->getHashName() == GetHashValue32("save")) {
            break;
        }
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetListBox__22cOVState_PAUSE_OPTIONSP10cUIListBoxUi);
#ifdef SKIP_ASM
int cOVState_PAUSE_OPTIONS::onWidgetListBox(cUIListBox*, unsigned int event)
{
    return event != cUIListBox::kONPREVIOUS ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_PLAYEVENT;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetPair__22cOVState_PAUSE_OPTIONSP7cUIPairUi);
#ifdef SKIP_ASM
int cOVState_PAUSE_OPTIONS::onWidgetPair(cUIPair*, unsigned int event)
{
    return event != cUIPair::kONNEXT ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_PLAYEVENT;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
// Says what went wrong in the network game, and asks the server whether it is still there: that tells a lost opponent
// from a lost connection of our own. (Reads cGameComm_mGameComm before it tests it for 0, as retail does.)
void cOVState_PAUSE_ONLINE_ERROR::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("265InGameError"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cUIText* subTitle = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("SubTitle"));
    if (subTitle != 0) {
        subTitle->setUnicodeStringByID(GetHashValue32("kT_OVROnlineError"));
    }
    cUIText* error = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextError"));
    if (error != 0) {
        error->setVisible(1);
        error->setWrap(true);
        int discTray = cGameComm::kCheatDiscTrayOpened;     // (retail keeps this one in a register for both tests)
        if (cGameComm_mGameComm->mCheating[0] != 0) {
            if (cGameComm_mGameComm->mCheating[0] == discTray) {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNExcessiveDelay"));
            } else if (cGameComm_mGameComm->mCheating[0] == cGameComm::kCheatTooManyPauses) {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNExcessiveDelay"));
            } else if (cGameComm_mGameComm->mCheating[0] == cGameComm::kCheatTooManyUnplugs) {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNExcessiveDelay"));
            } else {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNCheatDetected"));
            }
        } else if (cGameComm_mGameComm->mCheating[1] != 0) {
            mbShouldDisplayAuxInfo = 0;
            if (cGameComm_mGameComm->mCheating[1] == discTray) {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            } else if (cGameComm_mGameComm->mCheating[1] == cGameComm::kCheatTooManyPauses) {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            } else if (cGameComm_mGameComm->mCheating[1] == cGameComm::kCheatTooManyUnplugs) {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            } else {
                error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            }
        } else if (cGameComm_mGameComm->mRemoteEndGame != 0) {
            error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNOpponentQuit"));
            mbShouldDisplayAuxInfo = 0;
        } else if (cGameComm_mGameComm->mRemoteDisconnected != 0) {
            mbShouldDisplayAuxInfo = 0;
            error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNOpponentQuit"));
        } else {
            mbShouldDisplayAuxInfo = 0;
            error->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
        }
        cUIText* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Text_CancelGame"));
        if (widget != 0) {
            if (cGameComm_mGameComm->mLocalFinishedRace != 0) {
                widget->setUnicodeStringByID(GetHashValue32("kT_BTNOK"));
            } else {
                widget->setUnicodeStringByID(GetHashValue32("kT_OVRCancelEvent"));
            }
            widget->setVisible(0);
            widget->setMiscData(eOptionCancel);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Cancelps2X"));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Continueps2X"));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("CancelButtonBack"));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ContinueButtonBack"));
        if (widget != 0) {
            widget->setVisible(0);
        }
        setContinueOptionVisible(0);
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->startServerPing(LobbyMan_mLobbyMan->mServerAddr, 3);
        miStartPingTick = cAppMan_TheAppMan->TimerTick;
        enableCancelButton(false);
        cUIText* info = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextInfo"));
        if (info != 0) {
            info->setUnicodeStringByID(GetHashValue32("kT_PauseErrorCheckingServer"));
        }
    } else {
        enableCancelButton(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onGainTransition__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
bool cOVState_PAUSE_ONLINE_ERROR::onGainTransition(bool)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onUpdate__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
// Waits for the server's answer, then lets the player choose.
void cOVState_PAUSE_ONLINE_ERROR::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && miStartPingTick != 0) {
        bool timedOut = gameComm->mPingTimer <= 0 && gameComm->mPingReceived == 0;
        if (timedOut) {
            gameComm->mPingResult = 0;
            displayPingTimedOut();
        } else {
            if (gameComm->mPingReceived == 0) {
                return;
            }
            bool canContinue = gameComm->mRaceInProgress != 0 && gameComm->mLocalFinishedRace == 0
                               && gameComm->mCheating[0] == 0;
            if (canContinue) {
                displayPingReceived();
            } else {
                mpScreen->getObjectByHashName(GetHashValue32("TextInfo"))->setVisible(0);
            }
        }
        enableCancelButton(true);
        miStartPingTick = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", enableCancelButton__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::enableCancelButton(bool enable)
{
    cUIThing* text = mpScreen->getObjectByHashName(GetHashValue32("Text_CancelGame"));
    text->setVisible(enable);
    text->setStatic(!enable);
    if (enable) {
        cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
        menu->setFocus(1);
        menu->setSelectedByIndex(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetEvent__27cOVState_PAUSE_ONLINE_ERRORP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::onWidgetEvent(cUIThing* pWidget, unsigned int event)
{
    if (pWidget == 0) {
        return;
    }
    switch (event) {
    case kONNEXT:
        doContinueCancel(pWidget, event);
        break;
    case kONGAINFOCUS:
        if (pWidget->getHashName() == GetHashValue32("Text_CancelGame")) {
            setCancelHighLight(true);
            setContinueHighLight(false);
        } else if (pWidget->getHashName() == GetHashValue32("Text_ContinueGame")) {
            setContinueHighLight(true);
            setCancelHighLight(false);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", displayPingTimedOut__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::displayPingTimedOut()
{
    if (mpScreen != 0) {
        cUIText* info = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextInfo"));
        if (info != 0 && mbShouldDisplayAuxInfo != 0) {
            info->setUnicodeStringByID(GetHashValue32("kT_PauseErrorServerCheckTimedOut"));
        }
        info->setVisible(mbShouldDisplayAuxInfo);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", displayPingReceived__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
// The server answered, so it is the opponent who is gone: the race can go on without them.
void cOVState_PAUSE_ONLINE_ERROR::displayPingReceived()
{
    if (mpScreen != 0) {
        cUIText* info = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextInfo"));
        if (info != 0 && mbShouldDisplayAuxInfo != 0) {
            info->setUnicodeStringByID(GetHashValue32("kT_PauseErrorOpponentDisconnected"));
        }
        info->setVisible(mbShouldDisplayAuxInfo);
        setContinueOptionVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", doContinueCancel__27cOVState_PAUSE_ONLINE_ERRORP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::doContinueCancel(cUIThing* pWidget, unsigned int)
{
    getEngine()->mStateStack.pop(1);
    mAttrBits.mMode = kLOSEFOCUS;
    mAttrBits.mPendingDelete = 1;
    switch (pWidget->getMiscData()) {
    case eOptionContinue:
        SSXApp->getGame()->getAI()->finishRemotePlayer();
        cPauseState::pop();
        break;
    case eOptionCancel:
    default:
        SSXApp->getGame()->exit(0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setContinueOptionVisible__27cOVState_PAUSE_ONLINE_ERRORi);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::setContinueOptionVisible(int visible)
{
    cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Text_ContinueGame"));
    if (widget != 0) {
        ((cUIText*)widget)->setUnicodeStringByID(GetHashValue32("kT_OVRContinueRacing"));
        widget->setStatic(visible ^ 1);
        widget->setVisible(visible);
        widget->setMiscData(eOptionContinue);
    }
    widget = mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (widget != 0 && visible) {
        ((cUIMenu*)widget)->setSelectedByIndex(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setContinueHighLight__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::setContinueHighLight(bool highlight)
{
    cUIThing* text = mpScreen->getObjectByHashName(GetHashValue32("Text_ContinueGame"));
    cUIThing* button = mpScreen->getObjectByHashName(GetHashValue32("Continueps2X"));
    cUIThing* back = mpScreen->getObjectByHashName(GetHashValue32("ContinueButtonBack"));
    if (highlight) {
        text->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
    } else {
        text->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    }
    button->setVisible(highlight);
    back->setVisible(highlight);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setCancelHighLight__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
void cOVState_PAUSE_ONLINE_ERROR::setCancelHighLight(bool highlight)
{
    cUIThing* text = mpScreen->getObjectByHashName(GetHashValue32("Text_CancelGame"));
    cUIThing* button = mpScreen->getObjectByHashName(GetHashValue32("Cancelps2X"));
    cUIThing* back = mpScreen->getObjectByHashName(GetHashValue32("CancelButtonBack"));
    if (highlight) {
        text->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
    } else {
        text->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    }
    button->setVisible(highlight);
    back->setVisible(highlight);
}
#endif
