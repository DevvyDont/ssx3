#include "common.h"
#include "ui/uithing.h"
#include "be/beinterface.h"
#include "ui/uiengine.h"
#include "sound/ssxaudio.h"
#include "fe/ovstatepause.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ui/uiscreen.h"
#include "ui/uimenu.h"
#include "ui/uitext.h"
#include "pc_hook.h"
#include "be/be.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/festaterewards.h"
#include "fe/hudradar.h"
#include "fe/ovstatehud.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstates.h"
#include "fe/uitemplatemap.h"
#include "libc.h"
#include "main/ssxappdtor.h"
#include "sound/audiointerface.h"
#include "fe/festateaudiooptions.h"
#include "main/gamestate.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ovstate.h"
#include "bx/appman.h"
#include "ui/uistate.h"
#include "be/beintnewrace.h"
#include "fe/ovstateheat.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "online/lobbyman.h"
#include "ai/rider.h"
#include "util/bxmemcard.h"
#include "ui/uislider.h"
#include "ui/uilistbox.h"
#include "main/gameviewman.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "online/voipman.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "be/belibrary.h"
#include "fe/festatecharequip.h"
#include "main/all_in_one_main.h"
#include "util/bxps2memcard.h"
#include "fe/ovstateprofile.h"

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__21cOVTemplate_PauseMenu);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "vtable.h"

// Declarations shared by the functions of this unit.
struct cUIText;









extern char* str_H_J[];


/**
 * Creates the pause menu ("31paus_freeride"): labels its up-to-8 option rows, decides which options are
 * enabled, pauses audio.
 *
 * Options come from the state's list (mPauseMenuOptions, mPauseMenuNumOptions entries): return, restart event, options,
 * audio, quit, give up, challenge and competition quits, session, transport, messages. In game state 0xB give up is
 * disabled; offline, when cGame::canUserActivatePauseMenu() fails or a controller is unplugged, only return stays
 * enabled. Restores the last selection.
 */
void cOVTemplate_PauseMenu::onCreateScreen()
{
    cOVTemplate_PauseMenu* self = this;
    char name[2];
    self->mHashName = GetHashValue32("cOVTemplate_PauseMenu");
    cUIEngine* engine = self->mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(self, GetHashValue32("31paus_freeride"), 0);
    self->mpPauseScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVStateManager::addPDATemplate();
    self->cOVState::onCreateScreen();
    // PC: an imported track's pause menu has no Transport or Map (pc/tracks)
    PC_HOOK(track_pause_menu, self->mPauseMenuOptions, &self->mPauseMenuNumOptions);
    // PC: online, the 2003 network game's rows: Return, Options, Quit (pc/net/pause.cpp)
    PC_HOOK(pause_menu, self->mPauseMenuOptions, &self->mPauseMenuNumOptions);
    memset(name, 0, 2);
    for (int i = 0; i < 8; i++) {
        name[0] = '0' + i;
        cUIThing* textObj = self->mpPauseScreen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0) {
            if (i < self->mPauseMenuNumOptions) {
                int nameHash = GetHashValue32(str_H_J[self->mPauseMenuOptions[i]]);
                cUILocaleInterface* mgr = self->mpEngine->mpLocaleInterface;
                if (mgr->getStringByHash(nameHash) != 0) {
                    ((cUIText*)textObj)->setUnicodeStringByID(nameHash);
                } else {
                    ((cUIText*)textObj)->setAsciiString(str_H_J[self->mPauseMenuOptions[i]]);
                }
                textObj->mMiscData = self->mPauseMenuOptions[i];
            } else {
                textObj->setVisible(0);
                textObj->setStatic(1);
            }
        }
    }
    // PC: online, the private lobby's host's End match row (pc/net/pause.cpp)
    PC_HOOK(pause_menu_text, self->mpPauseScreen, self->mPauseMenuOptions, self->mPauseMenuNumOptions);
    self->mMoveIcons = 1;
    self->mNewMailAlphaDiff = 0.05f;
    self->mNewMailAlpha = 0.0f;
    self->mScreenExiting = 0;
    int i;
    for (i = 0; i < 14; i++) {
        self->mPauseOptionUnlocked[i] = 1;
    }
    if (SSXApp->Game->mCurrentStateID == kGFSM_SectionLoad) {
        self->mPauseOptionUnlocked[6] = 0;
    }
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame == 0) {
        cGame* game = SSXApp->Game;
        if (game->canUserActivatePauseMenu() == 0 || SSXApp->Game->ControllerUnplugged != 0) {
            for (i = 0; i < 14; i++) {
                self->mPauseOptionUnlocked[i] = 0;
                if (i == 1) {
                    self->mPauseOptionUnlocked[i] = 1;
                }
            }
        }
    }
    cUIMenu* menu = (cUIMenu*)self->mpPauseScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (menu != 0) {
        menu->setSelectedByIndex(cOVTemplate_PauseMenu::mSelectedMenuIndex);
    }
    if (!PC_HOOK_HANDLED(pause_live, SSXApp->Game)) // PC: online, the race's sound plays on (pc/net/pause.cpp)
        cAudioInterface::bxAudio()->PauseAudio();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onGainTransition__21cOVTemplate_PauseMenub);
#ifdef SKIP_ASM
extern char str_pct_s_group[];

/**
 * On its first transition, shows only the PDA icon groups of the menu's options and stacks them 40 units
 * apart.
 *
 * @return 0
 */
bool cOVTemplate_PauseMenu::onGainTransition(bool)
{
    char buf[64];
    if (mMoveIcons != 0) {
        mMoveIcons = 0;
        for (int i = 0; i < 14; i++) {
            sprintf(buf, str_pct_s_group, gMenuItemIcons[i]);
            cUIThing* obj = mpPauseScreen->getObjectByHashName(GetHashValue32(buf));
            if (obj != 0) {
                obj->setVisible(0);
            }
        }
        for (int i = 0; i < 8; i++) {
            if (i < mPauseMenuNumOptions) {
                sprintf(buf, str_pct_s_group, gMenuItemIcons[mPauseMenuOptions[i]]);
                cUIThing* obj = mpPauseScreen->getObjectByHashName(GetHashValue32(buf));
                if (obj != 0) {
                    obj->setVisible(1);
                    t3Vector itemPos;
                    itemPos.x = 0.0f;
                    itemPos.z = 0.0f;
                    itemPos.y = (float)i * 40.0f;
                    obj->mPosition = itemPos;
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
/**
 * Recolours the pause menu rows for focus (selected or not, enabled or disabled), then gives the state focus.
 *
 * @param pPrevState  the state that had focus before, passed on to cUIState::onGainFocus()
 */
void cOVTemplate_PauseMenu::onGainFocus(cUIState* pPrevState)
{
    char buf[32];
    cUIThing* obj;
    int* sel = (int*)&mPauseMenuOptions;
    char* flags = (char*)&mPauseOptionUnlocked;
    int i = 0;
    while (i < 8 && (sprintf(buf, "%d", i),
                     obj = mpPauseScreen->getObjectByHashName(GetHashValue32(buf)),
                     i < mPauseMenuNumOptions)) {
        if (obj != 0) {
            if (i == cOVTemplate_PauseMenu::mSelectedMenuIndex) {
                if (*(int*)(flags + (*sel << 2)) != 0) {
                    obj->setColour(cOVTemplate_PauseMenu::selectedColour);
                } else {
                    obj->setColour(cOVTemplate_PauseMenu::selectedLockedColour);
                }
            } else {
                if (*(int*)(flags + (*sel << 2)) != 0) {
                    obj->setColour(cOVTemplate_PauseMenu::regularColour);
                } else {
                    obj->setColour(cOVTemplate_PauseMenu::lockedColour);
                }
            }
        }
        sel++;
        i++;
    }
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onLoseFocus__21cOVTemplate_PauseMenuP8cUIState);
#ifdef SKIP_ASM
/**
 * Does nothing when the pause menu loses focus; the body is empty.
 */
void cOVTemplate_PauseMenu::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onUpdate__21cOVTemplate_PauseMenu);
#ifdef SKIP_ASM
class cUIScreen;

/**
 * Pulses the "NewMail" icon while messages are waiting and closes the pause menu when an online pause times
 * out.
 *
 * The pulse runs in kOVSTATE_PAUSE_COMPETE, _BIGCHAL and _SPOKE when countUnreadMessages() reports mail. When the online
 * pause or overlay timeout reaches 0 it sends an unpause, plays "trans_out", removes the PDA and pops the pause state.
 */
void cOVTemplate_PauseMenu::onUpdate()
{
    int st = mPauseMenuType;
    if ((st == kOVSTATE_PAUSE_COMPETE || st == kOVSTATE_PAUSE_BIGCHAL || st == kOVSTATE_PAUSE_SPOKE)
        && countUnreadMessages() > 0)
    {
        float phase = mNewMailAlpha + mNewMailAlphaDiff;
        mNewMailAlpha = phase;
        if (phase >= 1.0f)
        {
            mNewMailAlpha = 1.0f;
            mNewMailAlphaDiff = -mNewMailAlphaDiff;
        }
        else if (phase < 0.0f)
        {
            mNewMailAlpha = 0.0f;
            mNewMailAlphaDiff = -mNewMailAlphaDiff;
        }
        cUIThing* uiObj = mpPauseScreen->getObjectByHashName(GetHashValue32("NewMail"));
        if (uiObj != 0)
        {
            tARGB color = uiObj->mColour;
            color.A = mNewMailAlpha;
            uiObj->setColour(color);
        }
    }
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm == 0)
        return;
    int go = 0;
    if (gameComm->mPauseTimeout == 0 || gameComm->mOverlayTimeout == 0)
        go = 1;
    if (!go)
        return;
    cGameComm_mGameComm->sendPauseCmd(false);
    cGameComm* comm = cGameComm_mGameComm;
    comm->mPauseTimeout = -1;
    comm->mOverlayTimeout = -1;
    int frame = mpPauseScreen->getFrameByLabel(GetHashValue32("trans_out"));
    mpPauseScreen->playFrame(frame, 1);
    mScreenExiting = 1;
    cOVStateManager::removePDATemplate();
    mpEngine->mStateStack.pop(1);
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
}
#endif


//100%
INCLUDE_ASM("fe/ovstatepause", onDestroyScreen__21cOVTemplate_PauseMenu);
#ifdef SKIP_ASM
/**
 * Destroys the pause menu's screens: forgets its playing screen animation (+0xC4), then runs
 * cOVState::onDestroyScreen().
 *
 * The pointer at +0xC4 holds the result of cUIScreen::playFrame() while a frame animation plays.
 */
void cOVTemplate_PauseMenu::onDestroyScreen()
{
    mpThread = 0;
    cOVState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetMenu__21cOVTemplate_PauseMenuP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Swallows menu kONOPTION and kONMISC and refuses kONNEXT in the pause menu.
 *
 * @param menu  the menu (On Tour cUIMenu* pMenu), unused
 * @param event  menu event number (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, 0 for kONNEXT, otherwise 0x101
 */
int cOVTemplate_PauseMenu::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kONNEXT:
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetEvent__21cOVTemplate_PauseMenuP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
extern "C" void setPDAIconColor__21cOVTemplate_PauseMenuib(cOVTemplate_PauseMenu* self, int idx, bool on);
extern char* str_H_J_b[];


static inline void stopReplay_PMWE()
{
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->sendPauseCmd(false);
        cGameComm* gameComm = cGameComm_mGameComm;
        gameComm->mPauseTimeout = -1;
        gameComm->mOverlayTimeout = -1;
    }
}

/**
 * Handles the pause menu: runs the chosen option, resumes on back, and updates colours, icons and help on
 * highlight.
 *
 * Selecting a disabled option only plays sound 4. Return (1) and back resume the game, popping the pause
 * state;
 * restart, options, quit, give up, session, transport (map style 2) and messages open their overlays, audio
 * opens
 * cFEStateAudioOptions.
 *
 * @param pWidget  the option row (its option in mMiscData), or 0
 * @param event  widget event number: kONNEXT select, kONPREV back, kONGAINFOCUS highlight, kONLOSEFOCUS unhighlight
 */
void cOVTemplate_PauseMenu::onWidgetEvent(cUIThing* pWidget, unsigned int event)
{
    if (pWidget == 0)
        return;
    switch (event) {
    case cUIState::kONNEXT: {
        cUISoundInterface* snd = &gUISoundNull;
        if (mpEngine->mpSound != 0)
            snd = mpEngine->mpSound;
        cUIMenu* menu = static_cast<cUIMenu*>(mpPauseScreen->getObjectByHashName(GetHashValue32("Menu")));
        if (mPauseOptionUnlocked[pWidget->mMiscData] == 0) {
            snd->playSound(4);
            return;
        }
        snd->playSound(6);
        cOVTemplate_PauseMenu::mSelectedMenuIndex = menu->mScrollItemCurrent;
        int frame = mpPauseScreen->getFrameByLabel(GetHashValue32("trans_out"));
        mpPauseScreen->playFrame(frame, 1);
        mScreenExiting = 1;
        switch (pWidget->mMiscData) {
        case 1:
            stopReplay_PMWE();
            cOVStateManager::removePDATemplate();
            mpEngine->mStateStack.pop(1);
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            cAudioInterface::bxAudio()->ResumeAudio();
            break;
        case 2:
            cOVStateManager::mIsPauseDialog = 1;
            cOVStateManager::triggerOverlay(kOVSTATE_RESTART);
            break;
        case 3:
            cOVStateManager::triggerOverlay(kOVSTATE_PAUSE_OPTIONS);
            break;
        case 4: {
            cUIEngine* owner = SSXApp->Game->UI;
            char* popup = (char*)new ("cFEStateAudioOptions", 0, 0) cFEStateAudioOptions(owner, 0, 0);
            *(int*)(popup + 0x1C) = (*(int*)(popup + 0x1C) & ~0x3F00) | 0x100;
            owner->mStateStack.pushSpecial((cUIState*)popup, false, false);
            break;
        }
        case 5:
        case 13:
            if (PC_HOOK_HANDLED(pause_quit, pWidget->mMiscData)) // PC: online, leave as a drop (pc/net/pause.cpp)
                break;
            cOVStateManager::triggerOverlay(kOVSTATE_QUIT);
            break;
        case 6:
            cOVStateManager::triggerOverlay(kOVSTATE_GIVEUP);
            break;
        case 7:
            cOVStateManager::triggerOverlay(kOVSTATE_RESTARTCHALLENGE);
            break;
        case 8:
            cOVStateManager::triggerOverlay(kOVSTATE_QUITCHALLENGE);
            break;
        case 9:
            cOVStateManager::triggerOverlay(kOVSTATE_QUITCOMPETITION);
            break;
        case 10:
            cOVStateManager::triggerOverlay(kOVSTATE_MAP);
            break;
        case 11:
            cUITemplate_MAP::mMapStyle = 2;
            cOVStateManager::triggerOverlay(kOVSTATE_TRANSPORT);
            break;
        case 12:
            cOVStateManager::triggerOverlay(kOVSTATE_MESSAGECENTER);
            break;
        }
        break;
    }
    case cUIState::kONPREV:
        stopReplay_PMWE();
        cOVStateManager::removePDATemplate();
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
        mpEngine->mStateStack.pop(1);
        cAudioInterface::bxAudio()->ResumeAudio();
        break;
    case cUIState::kONGAINFOCUS: {
        if (mScreenExiting == 0) {
            if (mPauseOptionUnlocked[pWidget->mMiscData] != 0)
                pWidget->setColour(cOVTemplate_PauseMenu::selectedColour);
            else
                pWidget->setColour(cOVTemplate_PauseMenu::selectedLockedColour);
            if (mScreenExiting == 0)
                setPDAIconColor(pWidget->mMiscData, true);
        }
        cUIText* text = (cUIText*)mpPauseScreen->getObjectByHashName(GetHashValue32("help0"));
        if (text != 0) {
            text->setUnicodeStringByID(GetHashValue32(str_H_J_b[pWidget->mMiscData]));
            // PC: online, Quit's and End match's help lines say what they do (pc/net/pause.cpp)
            PC_HOOK(pause_menu_help, text, pWidget->mMiscData);
        }
        break;
    }
    case cUIState::kONLOSEFOCUS:
        if (mScreenExiting != 0)
            return;
        if (mPauseOptionUnlocked[pWidget->mMiscData] != 0)
            pWidget->setColour(cOVTemplate_PauseMenu::regularColour);
        else
            pWidget->setColour(cOVTemplate_PauseMenu::lockedColour);
        if (mScreenExiting == 0)
            setPDAIconColor(pWidget->mMiscData, false);
        break;
    case cUIState::kONSTART:
    case cUIState::kONSELECT:
    case cUIState::kONOPTION:
    case cUIState::kONMISC:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onInputBegin__21cOVTemplate_PauseMenuP8cUIInput);
#ifdef SKIP_ASM
/**
 * Does no input handling for the pause menu and reports the input as not handled.
 *
 * @return always 0
 */
bool cOVTemplate_PauseMenu::onInputBegin(cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setPDAIconColor__21cOVTemplate_PauseMenuib);
#ifdef SKIP_ASM
struct cUIScreen;

/**
 * Plays an option's PDA icon animation: "<icon>_S" when it gains focus, "<icon>_R" (release) when it loses
 * it.
 *
 * @param idx  the option (On Tour type), indexing the icon names
 * @param on  nonzero for focus (On Tour focus)
 */
void cOVTemplate_PauseMenu::setPDAIconColor(int idx, bool on)
{
    char buf[64];
    if (on) {
        sprintf(buf, "%s_S", gMenuItemIcons[idx]);
        unsigned short frame = mpPauseScreen->getFrameByLabel(GetHashValue32(buf));
        if (frame != cUIScreen::kNoFrame && mpThread == 0) {
            mpThread = (cUIThread*)mpPauseScreen->playFrame(frame, 1);
        }
    } else {
        sprintf(buf, "%s_R", gMenuItemIcons[idx]);
        unsigned short frame = mpPauseScreen->getFrameByLabel(GetHashValue32(buf));
        if (frame != cUIScreen::kNoFrame) {
            mpThread->mCurrentFrameNumber = frame;
            mpThread->mLastFrameNumber = 0xFFFF;
            mpThread = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__22cOVState_PAUSE_COMPETE);
#ifdef SKIP_ASM
/**
 * Builds pause overlay 1's screen: sets its 6 menu options from gPauseCompeteMenu, then runs the shared pause-menu screen
 * setup.
 *
 * Sets +0xBC (On Tour mPauseMenuNumOptions) to 6, copies that many option ids from gPauseCompeteMenu into the array at +0x9C
 * (On Tour mPauseMenuOptions), sets the menu type +0x110 (On Tour mPauseMenuType) to 1 and calls
 * cOVTemplate_PauseMenu::onCreateScreen. It is the onCreateScreen slot (+0x24) of cOVState_PAUSE_COMPETE_vtbl, the vtable
 * cOVStateManager::triggerOverlay gives overlay 1 (the career (game path 0) event pause that cOVStateManager::triggerPauseMenu opens).
 */
void cOVState_PAUSE_COMPETE::onCreateScreen()
{
    int i;
    mPauseMenuNumOptions = 6;
    for (i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseCompeteMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_COMPETE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__22cOVState_PAUSE_BIGCHAL);
#ifdef SKIP_ASM
/**
 * Builds pause overlay 2's screen: sets its 6 menu options from gPauseBigChallengeMenu, then runs the shared pause-menu screen
 * setup.
 *
 * Sets +0xBC (On Tour mPauseMenuNumOptions) to 6, copies that many option ids from gPauseBigChallengeMenu into the array at +0x9C
 * (On Tour mPauseMenuOptions), sets the menu type +0x110 (On Tour mPauseMenuType) to 2 and calls
 * cOVTemplate_PauseMenu::onCreateScreen. It is the onCreateScreen slot (+0x24) of cOVState_PAUSE_BIGCHAL_vtbl, the vtable
 * cOVStateManager::triggerOverlay gives overlay 2 (the local-mission pause that cOVStateManager::triggerPauseMenu opens).
 */
void cOVState_PAUSE_BIGCHAL::onCreateScreen()
{
    int i;
    mPauseMenuNumOptions = 6;
    for (i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseBigChallengeMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_BIGCHAL;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__23cOVState_PAUSE_FREERIDE);
#ifdef SKIP_ASM
/**
 * Builds pause overlay 3's screen: sets its 7 menu options from gPauseFreerideMenu, then runs the shared pause-menu screen
 * setup.
 *
 * Sets +0xBC (On Tour mPauseMenuNumOptions) to 7, copies that many option ids from gPauseFreerideMenu into the array at +0x9C
 * (On Tour mPauseMenuOptions), sets the menu type +0x110 (On Tour mPauseMenuType) to 3 and calls
 * cOVTemplate_PauseMenu::onCreateScreen. It is the onCreateScreen slot (+0x24) of cOVState_PAUSE_FREERIDE_vtbl, the vtable
 * cOVStateManager::triggerOverlay gives overlay 3 (the freeride (cGameMode 4) pause that cOVStateManager::triggerPauseMenu opens).
 */
void cOVState_PAUSE_FREERIDE::onCreateScreen()
{
    int i;
    mPauseMenuNumOptions = 7;
    for (i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseFreerideMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_FREERIDE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__20cOVState_PAUSE_SPOKE);
#ifdef SKIP_ASM
/**
 * Builds pause overlay 4's screen: sets its 5 menu options from gPauseSpokeMenu, then runs the shared pause-menu screen
 * setup.
 *
 * Sets +0xBC (On Tour mPauseMenuNumOptions) to 5, copies that many option ids from gPauseSpokeMenu into the array at +0x9C
 * (On Tour mPauseMenuOptions), sets the menu type +0x110 (On Tour mPauseMenuType) to 4 and calls
 * cOVTemplate_PauseMenu::onCreateScreen. It is the onCreateScreen slot (+0x24) of cOVState_PAUSE_SPOKE_vtbl, the vtable
 * cOVStateManager::triggerOverlay gives overlay 4 (the game-state-11 pause that cOVStateManager::triggerPauseMenu opens).
 */
void cOVState_PAUSE_SPOKE::onCreateScreen()
{
    int i;
    mPauseMenuNumOptions = 5;
    for (i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gPauseSpokeMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_SPOKE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__24cOVState_PAUSE_QUICKPLAY);
#ifdef SKIP_ASM
/**
 * Builds pause overlay 5's screen: sets its 5 menu options from gQuickPlayMenu, then runs the shared pause-menu screen
 * setup.
 *
 * Sets +0xBC (On Tour mPauseMenuNumOptions) to 5, copies that many option ids from gQuickPlayMenu into the array at +0x9C
 * (On Tour mPauseMenuOptions), sets the menu type +0x110 (On Tour mPauseMenuType) to 5 and calls
 * cOVTemplate_PauseMenu::onCreateScreen. It is the onCreateScreen slot (+0x24) of cOVState_PAUSE_QUICKPLAY_vtbl, the vtable
 * cOVStateManager::triggerOverlay gives overlay 5 (the fallback pause that cOVStateManager::triggerPauseMenu opens).
 */
void cOVState_PAUSE_QUICKPLAY::onCreateScreen()
{
    int i;
    mPauseMenuNumOptions = 5;
    for (i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = gQuickPlayMenu[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_QUICKPLAY;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__21cOVState_PAUSE_ONLINE);
#ifdef SKIP_ASM
/**
 * Online pause overlay: fills in its menu items before the pause menu screen is built.
 *
 * Uses the three items of gOnlinePauseMenu (On Tour gOnlinePauseMenu), or the two of gSystemInitiatedPauseMenu (gSystemInitiatedPauseMenu)
 * when cGame::canUserActivatePauseMenu (On Tour cGame::canUserActivatePauseMenu) returns 0; copies them to +0x9C with the count at
 * +0xBC, sets +0x110 to 6 and runs cOVTemplate_PauseMenu::onCreateScreen.
 */
void cOVState_PAUSE_ONLINE::onCreateScreen()
{
    int* items = gOnlinePauseMenu;
    mPauseMenuNumOptions = 3;
    if (SSXApp->Game->canUserActivatePauseMenu() == 0) {
        items = gSystemInitiatedPauseMenu;
        mPauseMenuNumOptions = 2;
    }
    int i;
    for (i = 0; i < mPauseMenuNumOptions; i++) {
        mPauseMenuOptions[i] = items[i];
    }
    mPauseMenuType = kOVSTATE_PAUSE_ONLINE;
    cOVTemplate_PauseMenu::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__22cOVState_PAUSE_OPTIONS);
#ifdef SKIP_ASM
extern "C" int addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int idx);
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);

// The pause-options settings word (same layout as cOVState_PAUSE_OPTIONS::onWidgetEvent's view). Member names are
// tBEOptionDB's (be/beintoption.h, [O]); a view because the two flag bits are read signed here.
struct sOptions_PO {
    unsigned int iRadioBigVolume : 4;
    unsigned int iCharVolume : 4;
    unsigned int iSFXVolume : 4;
    unsigned int pad12 : 4;
    int iUseArcadeSFX : 1;
    int iUseDJSpeech : 1;
    unsigned int pad18 : 12;
    unsigned int iHUDDetail : 2;
    int data[0x288 / 4 - 1];
};

// The options interface's view of the same word (unsigned flag bits).
struct sOptionsU_PO {
    unsigned int iRadioBigVolume : 4;
    unsigned int iCharVolume : 4;
    unsigned int iSFXVolume : 4;
    unsigned int pad12 : 4;
    unsigned int iUseArcadeSFX : 1;
    unsigned int iUseDJSpeech : 1;
    unsigned int pad18 : 12;
    unsigned int iHUDDetail : 2;
    int data[0x288 / 4 - 1];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the program; view bound by asm label
extern sOptions_PO cBEOptionInterface_mOption_PO __asm__("cBEOptionInterface_mOption");

// PORT: reinterprets the settings global with unsigned flag bits (the options interface's inline getOptions)
static inline sOptionsU_PO Options_PO()
{
    return *(sOptionsU_PO*)&cBEOptionInterface_mOption_PO;
}

static inline sOptions_PO Cfg_PO()
{
    return cBEOptionInterface_mOption_PO;
}


// Looks up a localized string by the hash of its name.
static inline unsigned short* getString_PO(char* name)
{
    cFELocale* loc = SSXApp->FELocale;
    return loc->getStringByHash(GetHashValue32(name));
}

static inline cUIThing* find_PO(cUIState* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

struct sText_PO {
    unsigned short buf[0x140];
    operator unsigned short*() { return buf; }
};

static inline void setFormatted_PO(void* obj, char* name, int n)
{
    sText_PO text;
    unsigned short* s = getString_PO(name);
    if (s != 0) {
        sprintf1(text, s, n);
        ((cUIText*)obj)->setUnicodeString(text);
    }
}

static inline cGameViewMan* views_PO()
{
    return SSXApp->Game->ViewMan;
}

/**
 * Builds the in-game options screen ("37beoptions") and loads every widget from the current settings.
 *
 * List boxes: HUD (0lb: Full / Minimal / None, settings word cBEOptionInterface_mOption bits 30-31), player 1 and 2 camera
 * (1lb / 2lb: Near / Mid / Far = camera types 0x3C-0x3E, preselected from each game view's chase camera;
 * "camera select" / "camera 2 select" get kT_CMNCameraVar with 1 / 2), DJ and arcade audio (7lb / 8lb: Off /
 * On, bits 17 / 16). The 12-step sliders 4sl / 5sl / 6sl take the music, effects and speech volumes (bits
 * 0-3, 8-11, 4-7), and all five audio settings are reapplied to the audio object.
 * In a network game the EA Talk widgets (EATalkPair, EATalk, EATalksl) are shown and made selectable, and the
 * voice slider (0..10) is loaded from cVoipMan::getVoiceLevel's level / 10, calling cVoipMan::turnVoiceOff below level 10, else
 * cVoipMan::turnVoiceOn (probably voice off / on); otherwise EATalk is hidden and made static in its static colour.
 * setStatic / setUseStaticColour are vtable slots 8 / 25 (cUIThing::setStatic / cUIText::setUseStaticColour).
 */
void cOVState_PAUSE_OPTIONS::onCreateScreen()
{
    unsigned char sel;
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("37beoptions"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cBE::getBE()->getInterface(4);    // the options interface (its getOptions reads the static block)
    {
        cUIListBox* w = (cUIListBox*)find_PO(this, "0lb");
        if (w != 0) {
            w->addEntryByStringID(GetHashValue32("kT_CMNHUDFull"), 0);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_CMNHUDMinimal"), 1);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_CMNHUDNone"), 2);
            if (w->getEntryByData(Options_PO().iHUDDetail, &sel))
                w->setCurrentEntryByIndex(sel);
        }
    }
    {
        cUIListBox* w = (cUIListBox*)find_PO(this, "1lb");
        if (w != 0) {
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_OVRCMNNear"), 0x3C);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_OVRCMNMid"), 61);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_OVRCMNFar"), 0x3E);
            cCamera* camera = views_PO()->PlayerCamera[0];
            if (w->getEntryByData(camera->ChaseController->LatestAlgoType, &sel))
                w->setCurrentEntryByIndex(sel);
            void* cameraLabel = find_PO(this, "camera select");
            if (cameraLabel != 0) {
                setFormatted_PO(cameraLabel, "kT_CMNCameraVar", 1);
            }
        }
    }
    {
        cUIListBox* w = (cUIListBox*)find_PO(this, "2lb");
        if (w != 0) {
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_OVRCMNNear"), 0x3C);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_OVRCMNMid"), 61);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_OVRCMNFar"), 0x3E);
            cGameViewMan* views = views_PO();
            if (views->m_uiNumView >= 2) {
                cCamera* camera = views->PlayerCamera[1];
                if (w->getEntryByData(camera->ChaseController->LatestAlgoType, &sel))
                    w->setCurrentEntryByIndex(sel);
            }
            void* cameraLabel = find_PO(this, "camera 2 select");
            if (cameraLabel != 0) {
                setFormatted_PO(cameraLabel, "kT_CMNCameraVar", 2);
            }
        }
    }
    {
        cUISlider* w = (cUISlider*)find_PO(this, "4sl");
        if (w != 0) {
            w->mNumValues = 12;
            w->mValue = Options_PO().iRadioBigVolume;
            cAudioInterface::bxAudio()->ApplyMusicVolume(Cfg_PO().iRadioBigVolume);
        }
    }
    {
        cUISlider* w = (cUISlider*)find_PO(this, "5sl");
        if (w != 0) {
            w->mNumValues = 12;
            w->mValue = Options_PO().iSFXVolume;
            cAudioInterface::bxAudio()->SetSFXVolume(Cfg_PO().iSFXVolume);
        }
    }
    {
        cUISlider* w = (cUISlider*)find_PO(this, "6sl");
        if (w != 0) {
            w->mNumValues = 12;
            w->mValue = Options_PO().iCharVolume;
            cAudioInterface::bxAudio()->ApplySpeechVolume(Cfg_PO().iCharVolume);
        }
    }
    {
        cUIListBox* w = (cUIListBox*)find_PO(this, "7lb");
        if (w != 0) {
            w->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_CMNOn"), 1);
            unsigned char sel2;
            if (w->getEntryByData(Options_PO().iUseDJSpeech, &sel2))
                w->setCurrentEntryByIndex(sel2);
            cAudioInterface::bxAudio()->SetDJSpeech(Cfg_PO().iUseDJSpeech != 0);
        }
    }
    {
        cUIListBox* w = (cUIListBox*)find_PO(this, "8lb");
        if (w != 0) {
            w->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
            addEntryByStringID__10cUIListBoxUiPv(w, GetHashValue32("kT_CMNOn"), 1);
            unsigned char sel3;
            if (w->getEntryByData(Options_PO().iUseArcadeSFX, &sel3))
                w->setCurrentEntryByIndex(sel3);
            cAudioInterface::bxAudio()->SetArcadeSFX(Cfg_PO().iUseArcadeSFX != 0);
        }
    }
    cUIThing* eaTalkPair = find_PO(this, "EATalkPair");
    if (eaTalkPair != 0) {
        eaTalkPair->setVisible(0);
        eaTalkPair->setStatic(1);
    }
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        cUIThing* talkPair = find_PO(this, "EATalkPair");
        cUIThing* talkItem = find_PO(this, "EATalk");
        // "EATalksl" is the chat volume slider, like the screen's other "<n>sl" widgets
        cUISlider* talkSlider = static_cast<cUISlider*>(find_PO(this, "EATalksl"));
        if (talkPair != 0 && talkItem != 0 && talkSlider != 0) {
            talkPair->setVisible(1);
            talkPair->setStatic(0);
            talkItem->setVisible(1);
            talkItem->setStatic(0);
            talkSlider->setVisible(1);
            talkSlider->setStatic(0);
            talkSlider->mNumValues = 10;
            int level;
            int max;
            ((cVoipMan*)VoipMan)->getVoiceLevel(&level, &max);
            talkSlider->mValue = level / 10;
            if (level < 10) {
                ((cVoipMan*)VoipMan)->turnVoiceOff();
            } else {
                ((cVoipMan*)VoipMan)->turnVoiceOn();
            }
        }
    } else {
        // "EATalk" is the chat item's text (cUIText's static colour and setUseStaticColour)
        cUIText* eaTalk = static_cast<cUIText*>(find_PO(this, "EATalk"));
        if (eaTalk != 0) {
            eaTalk->setUseStaticColour(1);
            eaTalk->mStaticColour = gStaticColour;
            eaTalk->setStatic(1);
            eaTalk->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onPreRender2D__22cOVState_PAUSE_OPTIONS);
#ifdef SKIP_ASM

static inline bool isField_FA100(signed char* g, int off, int v)
{
    return g[off] == v;
}

/**
 * Greys out the in-game options that do not apply to the current game, every frame before the 2D render.
 *
 * Outside a local two-player game (a network game, or newRace cGamePath != 2) object "2" is made static (slot
 * 8, setStatic) and "camera 2 select" / "2lb" are greyed out (DisableTextWidget: static, alpha at most
 * 0.5). "save" is greyed out unless cGameMode is 4 (free ride in the game-flow notes).
 */
void cOVState_PAUSE_OPTIONS::onPreRender2D()
{
    cBE::getBE()->getInterface(0);
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 || !isField_FA100((signed char*)&cBENewRaceInterface_newRace, 73, 2)) {
        cUIThing* pair2 = mpScreen->getObjectByHashName(GetHashValue32("2"));
        if (pair2 != 0) {
            pair2->setStatic(1);
        }
        cUIThing* camSelect2 = mpScreen->getObjectByHashName(GetHashValue32("camera 2 select"));
        if (camSelect2 != 0) {
            DisableTextWidget(camSelect2);
        }
        cUIThing* label2 = mpScreen->getObjectByHashName(GetHashValue32("2lb"));
        if (label2 != 0) {
            DisableTextWidget(label2);
        }
    }
    if (!isField_FA100((signed char*)&cBENewRaceInterface_newRace, 72, 4)) {
        cUIThing* saveItem = mpScreen->getObjectByHashName(GetHashValue32("save"));
        if (saveItem != 0) {
            DisableTextWidget(saveItem);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetEvent__22cOVState_PAUSE_OPTIONSP8cUIThingUi);
#ifdef SKIP_ASM
struct sOptions_A238 {
    unsigned int iRadioBigVolume : 4;
    unsigned int iCharVolume : 4;
    unsigned int iSFXVolume : 4;
    unsigned int pad12 : 4;
    int iUseArcadeSFX : 1;
    int iUseDJSpeech : 1;
    unsigned int pad18 : 12;
    unsigned int iHUDDetail : 2;
    int data[0x288 / 4 - 1];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the program; view bound by asm label
extern sOptions_A238 cBEOptionInterface_mOption_A238 __asm__("cBEOptionInterface_mOption");

// The options interface (kind 4).
struct cBEOptionInterface_A238 : cBEInterface {
    sOptions_A238 getOptions() { return cBEOptionInterface_mOption_A238; }
};

static inline void SetRadioBigVolume_A238(unsigned char v) { cBEOptionInterface_mOption_A238.iRadioBigVolume = v; }
static inline void SetCharVolume_A238(unsigned char v) { cBEOptionInterface_mOption_A238.iCharVolume = v; }
static inline void SetSFXVolume_A238(unsigned char v) { cBEOptionInterface_mOption_A238.iSFXVolume = v; }

static inline bool IsId_A238(cUIThing* obj, char* key)
{
    int id = obj->mHashName;
    return id == GetHashValue32(key);
}

static inline cCamera* Camera_A238(int view)
{
    return SSXApp->Game->ViewMan->PlayerCamera[view];
}

/**
 * Handles the in-game options widgets: Save opens the profile save, Triangle closes the screen, and a changed
 * value is stored and applied at once.
 *
 * Cross (kONNEXT) on "save" pushes a new 0x27C-byte "Save Profile" state (cOVState_PROFILE::cOVState_PROFILE, kind
 * 0x2A) as a special state; Triangle (kONPREV) closes this state (cUIStateStack::pop).
 * A value change (kONCHANGE) writes the widget's value into the settings word cBEOptionInterface_mOption and applies
 * it: HUD mode, player 1 / 2 camera (cChaseCameraController_switchCamera_UserChange on game view 1 / 2), music /
 * effects / speech volume, DJ and arcade audio; in a network game EATalksl sets the voice level (value x 10). The
 * options interface's virtual slot 1 then runs, probably to commit the settings.
 *
 * @param obj  the widget (On Tour pWidget); nothing happens when it is null
 * @param msg  the widget event: kONNEXT Cross, kONPREV Triangle, kONCHANGE value changed
 */
// Pause-options widget handler: kONNEXT opens the sub-state, kONPREV pops, kONCHANGE applies a changed setting.
void cOVState_PAUSE_OPTIONS::onWidgetEvent(cUIThing* obj, unsigned int msg)
{
    if (obj == 0) {
        return;
    }
    cBEOptionInterface_A238* iface = (cBEOptionInterface_A238*)cBE::getBE()->getInterface(4);
    switch (msg) {
    case cUIState::kONNEXT:
        if (IsId_A238(obj, "save")) {
            cUIEngine* stack = SSXApp->Game->UI;
            cUIState* st = new ("Save Profile", 0x100, 0) cOVState_PROFILE(mpEngine, (unsigned char)mCurrentCtrl, 42);
            st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100;
            stack->mStateStack.pushSpecial(st, false, false);
        }
        break;
    case cUIState::kONPREV:
        mpEngine->mStateStack.pop(1);
        break;
    case cUIState::kONCHANGE:
        if (IsId_A238(obj, "0lb")) {
            cBEOptionInterface_mOption_A238.iHUDDetail = ((cUIListBox*)obj)->mCurrentEntry;
        } else if (IsId_A238(obj, "1lb")) {
            eCamAlgoType type = (eCamAlgoType)((cUIListBox*)obj)->getCurrentEntryData();
            Camera_A238(0)->ChaseController->switchCamera_UserChange(type);
        } else if (IsId_A238(obj, "2lb")) {
            eCamAlgoType type = (eCamAlgoType)((cUIListBox*)obj)->getCurrentEntryData();
            Camera_A238(1)->ChaseController->switchCamera_UserChange(type);
        } else if (IsId_A238(obj, "4sl")) {
            SetRadioBigVolume_A238(((cUISlider*)obj)->mValue);
            cAudioInterface::bxAudio()->ApplyMusicVolume(iface->getOptions().iRadioBigVolume);
        } else if (IsId_A238(obj, "5sl")) {
            SetSFXVolume_A238(((cUISlider*)obj)->mValue);
            cAudioInterface::bxAudio()->SetSFXVolume(iface->getOptions().iSFXVolume);
        } else if (IsId_A238(obj, "6sl")) {
            SetCharVolume_A238(((cUISlider*)obj)->mValue);
            cAudioInterface::bxAudio()->ApplySpeechVolume(iface->getOptions().iCharVolume);
        } else if (IsId_A238(obj, "7lb")) {
            cBEOptionInterface_mOption_A238.iUseDJSpeech = ((cUIListBox*)obj)->getCurrentEntryData() != 0;
            cAudioInterface::bxAudio()->SetDJSpeech(iface->getOptions().iUseDJSpeech != 0);
        } else if (IsId_A238(obj, "8lb")) {
            cBEOptionInterface_mOption_A238.iUseArcadeSFX = ((cUIListBox*)obj)->getCurrentEntryData() != 0;
            cAudioInterface::bxAudio()->SetArcadeSFX(iface->getOptions().iUseArcadeSFX != 0);
        }
        SSXApp->BE->getInterface(7);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && IsId_A238(obj, "EATalksl")) {
            int level;
            int max;
            ((cVoipMan*)VoipMan)->getVoiceLevel(&level, &max);
            level = ((cUISlider*)obj)->mValue * 10;
            ((cVoipMan*)VoipMan)->setVoiceLevel(level, max);
            if (level < 10) {
                ((cVoipMan*)VoipMan)->turnVoiceOff();
            } else {
                ((cVoipMan*)VoipMan)->turnVoiceOn();
            }
        }
        iface->submit();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onUpdate__22cOVState_PAUSE_OPTIONS);
#ifdef SKIP_ASM
struct cUIScreen;

/**
 * Closes the in-game options when an online pause or overlay timeout runs out.
 *
 * After cOVState::onUpdate(), if a cGameComm exists and its mPauseTimeout or mOverlayTimeout is 0, plays the
 * screen's "TransitionOut" frame and closes the state (cUIStateStack::pop).
 */
void cOVState_PAUSE_OPTIONS::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        int ok = gameComm->mPauseTimeout == 0 || gameComm->mOverlayTimeout == 0;
        if (ok) {
            int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
            if (frame != cUIScreen::kNoFrame) {
                mpScreen->playFrame((unsigned short)frame, 1);
            }
            mpEngine->mStateStack.pop(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetMenu__22cOVState_PAUSE_OPTIONSP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Tells the options menu how to react to a button: the press animation alone, or with the item's sound.
 *
 * Cross plays the sound only on the "save" item; Square and Circle never play it.
 *
 * @param menu  the options menu (On Tour pMenu)
 * @param key  the menu event: kONNEXT Cross, kONPREVIOUS Triangle, kONOPTION Square, kONMISC Circle
 *             (kISHIGHLIGHTABLE asks whether row @p index can be selected)
 * @param index  the visible row the event is about
 * @return 0x100 (animation only) for Square, Circle and Cross on any item but "save", else 0x101 (animation
 *         and sound)
 */
// Pause-menu key filter: returns 0x100 for kONOPTION / kONMISC and for kONNEXT unless the item is str_save, else 0x101.
int cOVState_PAUSE_OPTIONS::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int index)
{
    switch (key) {
    case cUIMenu::kONNEXT: {
        int id = ((cUIThing*)menu->mList.getByIndex(index))->mHashName;
        if (id == GetHashValue32("save")) {
            break;
        }
    }
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetListBox__22cOVState_PAUSE_OPTIONSP10cUIListBoxUi);
#ifdef SKIP_ASM
/**
 * Tells a list box how to react to input: Triangle animates silently, moves also play a sound.
 *
 * @param pListBox  the list box (unused)
 * @param Event  the list-box event (tUILBEvent): kONLEFT .. kONDOWN moves, kONPREVIOUS Triangle
 * @return 0x100 (animation only) for kONPREVIOUS, else 0x101 (animation and sound)
 */
int cOVState_PAUSE_OPTIONS::onWidgetListBox(cUIListBox* pListBox, unsigned int Event)
{
    return Event != cUIListBox::kONPREVIOUS ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetPair__22cOVState_PAUSE_OPTIONSP7cUIPairUi);
#ifdef SKIP_ASM
/**
 * Tells a pair widget how to react to input: Cross animates silently, Triangle also plays a sound.
 *
 * @param pPair  the pair widget (unused)
 * @param Event  the pair event: 0 Cross, 1 Triangle
 * @return 0x100 (animation only) for event 0, else 0x101 (animation and sound)
 */
int cOVState_PAUSE_OPTIONS::onWidgetPair(cUIPair* pPair, unsigned int Event)
{
    return Event != 0 ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onCreateScreen__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void enableCancelButton__27cOVState_PAUSE_ONLINE_ERRORb(cOVState_PAUSE_ONLINE_ERROR* self, bool on);
extern "C" void setContinueOptionVisible__27cOVState_PAUSE_ONLINE_ERRORi(cOVState_PAUSE_ONLINE_ERROR* self, int visible);

/**
 * Builds the online-error pause screen ("265InGameError"), picks the error text and starts checking the
 * server.
 *
 * TextError (word-wrapped) explains the cGameComm error: this machine's mCheating[0] kCheatDiscTrayOpened ..
 * kCheatTooManyUnplugs gives ExcessiveDelay and other values CheatDetected; the peer's mCheating[1], or no flag at all,
 * ConnectionLost; mRemoteEndGame or mRemoteDisconnected OpponentQuit. Every case but the first clears
 * mbShouldDisplayAuxInfo, the flag that gates the ping texts. TextError's attribute bit 0x80 (mAttr) is set.
 * Text_CancelGame reads kT_BTNOK after the local finish, else kT_OVRCancelEvent (choice 0); it, the four button
 * graphics and the continue option start hidden. With a cGameComm it pings the lobby server for 3 s (cGameComm::startServerPing),
 * stores the start time in miStartPingTick, hides Cancel (cOVState_PAUSE_ONLINE_ERROR::enableCancelButton) and shows
 * kT_PauseErrorCheckingServer; without one it shows Cancel. The TextError branch reads cGameComm_mGameComm before that
 * null check.
 */
void cOVState_PAUSE_ONLINE_ERROR::onCreateScreen()
{
    cUIEngine* eng = mpEngine;
    cUIScreen* scr = eng->addScreenByHashName(this, GetHashValue32("265InGameError"), 0);
    mpScreen = scr;
    if (scr != 0) {
        scr->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cUIText* subTitle = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("SubTitle"));
    if (subTitle != 0) {
        subTitle->setUnicodeStringByID(GetHashValue32("kT_OVROnlineError"));
    }
    cUIText* errorText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextError"));
    if (errorText != 0) {
        errorText->setVisible(1);
        cGameComm* gameComm = cGameComm_mGameComm;
        errorText->mAttr.mWrap = true;
        int localCheating = gameComm->mCheating[0];
        int one = 1;
        if (localCheating != 0) {
            if (localCheating == one) {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNExcessiveDelay"));
            } else if (localCheating == cGameComm::kCheatTooManyPauses) {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNExcessiveDelay"));
            } else if (localCheating == cGameComm::kCheatTooManyUnplugs) {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNExcessiveDelay"));
            } else {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNCheatDetected"));
            }
        } else if (gameComm->mCheating[1] != 0) {
            mbShouldDisplayAuxInfo = 0;
            int peerCheating = gameComm->mCheating[1];
            if (peerCheating == one) {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            } else if (peerCheating == cGameComm::kCheatTooManyPauses) {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            } else if (peerCheating == cGameComm::kCheatTooManyUnplugs) {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            } else {
                errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
            }
        } else if (gameComm->mRemoteEndGame != 0) {
            errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNOpponentQuit"));
            mbShouldDisplayAuxInfo = 0;
        } else if (gameComm->mRemoteDisconnected != 0) {
            mbShouldDisplayAuxInfo = 0;
            errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNOpponentQuit"));
        } else {
            mbShouldDisplayAuxInfo = 0;
            errorText->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNConnectionLost"));
        }
        cUIText* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Text_CancelGame"));
        if (widget != 0) {
            if (cGameComm_mGameComm->mLocalFinishedRace != 0) {
                widget->setUnicodeStringByID(GetHashValue32("kT_BTNOK"));
            } else {
                widget->setUnicodeStringByID(GetHashValue32("kT_OVRCancelEvent"));
            }
            widget->setVisible(0);
            widget->mMiscData = 0;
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
        miStartPingTick = (unsigned int)(cAppMan_TheAppMan->TimerTick);
        enableCancelButton(0);
        cUIText* infoText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextInfo"));
        if (infoText != 0) {
            infoText->setUnicodeStringByID(GetHashValue32("kT_PauseErrorCheckingServer"));
        }
    } else {
        enableCancelButton(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onGainTransition__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
/**
 * Ends the online-error pause overlay's gain transition at once.
 *
 * The state stack update cUIStateStack::updateLoop() ends a state's gain transition once this returns true.
 *
 * @return always true (transition finished)
 */
bool cOVState_PAUSE_ONLINE_ERROR::onGainTransition(bool)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onUpdate__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
extern "C" void displayPingTimedOut__27cOVState_PAUSE_ONLINE_ERROR(cOVState_PAUSE_ONLINE_ERROR* self);
extern "C" void displayPingReceived__27cOVState_PAUSE_ONLINE_ERROR(cOVState_PAUSE_ONLINE_ERROR* self);

/**
 * Per-frame update of the online error overlay: reports the result of the connection ping once it is known.
 *
 * Calls cOVState::onUpdate(). While a ping is pending (+0x9C) and cGameComm_mGameComm exists: if its timer (mPingTimer)
 * has run out with no reply (mPingReceived == 0), it clears the comm's mPingResult and shows the timed-out message
 * (cOVState_PAUSE_ONLINE_ERROR::displayPingTimedOut()). If a reply came, it shows the received message
 * (cOVState_PAUSE_ONLINE_ERROR::displayPingReceived()) when a race is in progress, the local rider has not finished and
 * mCheating[0] is clear, else it hides the "TextInfo" object. In both cases it then calls cOVState_PAUSE_ONLINE_ERROR::enableCancelButton(self, 1)
 * and clears +0x9C; with no reply and time left it waits.
 */
void cOVState_PAUSE_ONLINE_ERROR::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && (int)miStartPingTick != 0) {
        int timedOut = gameComm->mPingTimer <= 0 && gameComm->mPingReceived == 0;
        if (timedOut) {
            gameComm->mPingResult = 0;
            displayPingTimedOut();
        } else {
            if (gameComm->mPingReceived == 0) {
                return;
            }
            int received = gameComm->mRaceInProgress != 0 && gameComm->mLocalFinishedRace == 0 && gameComm->mCheating[0] == 0;
            if (received) {
                displayPingReceived();
            } else {
                mpScreen->getObjectByHashName(GetHashValue32("TextInfo"))->setVisible(0);
            }
        }
        enableCancelButton(1);
        miStartPingTick = (unsigned int)0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", enableCancelButton__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
/**
 * Shows or hides the online-error overlay's "Cancel game" option.
 *
 * Sets the "Text_CancelGame" text visible and live (setVisible(@p on), setStatic(!@p on)). When showing it, also gives
 * the "Menu_b" menu the focus (setFocus(1)) and selects its entry 1 (cUIMenu::setSelectedByIndex). The online-error
 * overlay's cOVState_PAUSE_ONLINE_ERROR::onCreateScreen and cOVState_PAUSE_ONLINE_ERROR::onUpdate call it.
 *
 * @param on  true to show and select the option, false to hide it and make it static
 */
void cOVState_PAUSE_ONLINE_ERROR::enableCancelButton(bool on)
{
    cUIThing* cancelText = mpScreen->getObjectByHashName(GetHashValue32("Text_CancelGame"));
    cancelText->setVisible(on);
    cancelText->setStatic(!on);
    if (on) {
        cUIMenu* menuWidget = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
        menuWidget->setFocus(1);
        menuWidget->setSelectedByIndex(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", onWidgetEvent__27cOVState_PAUSE_ONLINE_ERRORP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void doContinueCancel__27cOVState_PAUSE_ONLINE_ERRORP8cUIThingUi(cOVState_PAUSE_ONLINE_ERROR* self, cUIThing* item,
                                                             int msg);
extern "C" void setContinueHighLight__27cOVState_PAUSE_ONLINE_ERRORb(cOVState_PAUSE_ONLINE_ERROR* self, bool on);
extern "C" void setCancelHighLight__27cOVState_PAUSE_ONLINE_ERRORb(cOVState_PAUSE_ONLINE_ERROR* self, bool on);

/**
 * Online pause error overlay: handles its Continue/Cancel widgets.
 *
 * Ignores a null widget. kONNEXT (select) runs cOVState_PAUSE_ONLINE_ERROR::doContinueCancel; kONGAINFOCUS (focus)
 * highlights the widget gaining focus (Text_CancelGame or Text_ContinueGame) and unhighlights the other with
 * cOVState_PAUSE_ONLINE_ERROR::setCancelHighLight/cOVState_PAUSE_ONLINE_ERROR::setContinueHighLight.
 *
 * @param item  the widget
 * @param msg   the event (tUIStateEvent)
 */
void cOVState_PAUSE_ONLINE_ERROR::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (item == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        doContinueCancel(item, msg);
        break;
    case cUIState::kONGAINFOCUS: {
        int id = item->mHashName;
        if (id == GetHashValue32("Text_CancelGame")) {
            setCancelHighLight(true);
            setContinueHighLight(false);
        } else {
            int id2 = item->mHashName;
            if (id2 == GetHashValue32("Text_ContinueGame")) {
                setContinueHighLight(true);
                setCancelHighLight(false);
            }
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", displayPingTimedOut__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Reports that the server check timed out: TextInfo gets kT_PauseErrorServerCheckTimedOut.
 *
 * Called by the overlay update (cOVState_PAUSE_ONLINE_ERROR::onUpdate) when the ping runs out with no reply. The text is set only
 * while +0xA0 is set, and TextInfo's visibility is set to +0xA0 without a null check on the object.
 */
void cOVState_PAUSE_ONLINE_ERROR::displayPingTimedOut()
{
    if (mpScreen != 0) {
        cUIText* infoText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextInfo"));
        if (infoText != 0 && mbShouldDisplayAuxInfo != 0) {
            infoText->setUnicodeStringByID(GetHashValue32("kT_PauseErrorServerCheckTimedOut"));
        }
        infoText->setVisible(mbShouldDisplayAuxInfo);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", displayPingReceived__27cOVState_PAUSE_ONLINE_ERROR);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Reports that the server answered, so the opponent dropped: shows kT_PauseErrorOpponentDisconnected and the
 * continue option.
 *
 * Called by cOVState_PAUSE_ONLINE_ERROR::onUpdate when a reply came while the race runs, the local rider has not finished and this
 * machine is not flagged. The text is set only while +0xA0 is set; TextInfo's visibility becomes +0xA0 (no
 * null check), then setContinueOptionVisible(self, 1).
 */
void cOVState_PAUSE_ONLINE_ERROR::displayPingReceived()
{
    if (mpScreen != 0) {
        cUIText* infoText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextInfo"));
        if (infoText != 0 && mbShouldDisplayAuxInfo != 0) {
            infoText->setUnicodeStringByID(GetHashValue32("kT_PauseErrorOpponentDisconnected"));
        }
        infoText->setVisible(mbShouldDisplayAuxInfo);
        setContinueOptionVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", doContinueCancel__27cOVState_PAUSE_ONLINE_ERRORP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void finishRemotePlayer__3cAI(void* p);

/**
 * Online pause error overlay: continues the race without the lost player, or quits it.
 *
 * Pops the overlay off the UI stack and sets this state's transition bits; widget id eOptionContinue (its mMiscData)
 * finishes the remote player with cAI::finishRemotePlayer and restores the previous pause flags from the pause stack,
 * any other widget exits the game with cGame_exit(0).
 *
 * @param item  the widget that was selected
 * @param msg   the event (not read)
 */
void cOVState_PAUSE_ONLINE_ERROR::doContinueCancel(cUIThing* item, unsigned int msg)
{
    mpEngine->mStateStack.pop(1);
    mAttrState = (mAttrState & ~0x3F00) | 0x780;
    switch (item->mMiscData) {
    case eOptionContinue:
        finishRemotePlayer__3cAI(SSXApp->Game->AI);
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
        break;
    case eOptionCancel:
    default:
        SSXApp->Game->exit(0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setContinueOptionVisible__27cOVState_PAUSE_ONLINE_ERRORi);
#ifdef SKIP_ASM
/**
 * Shows or hides the "continue racing" choice of the online-error screen.
 *
 * Text_ContinueGame gets kT_OVRContinueRacing, is static while hidden (slot 8, setStatic), takes
 * visibility @p visible and choice 4, which cOVState_PAUSE_ONLINE_ERROR::doContinueCancel answers with cAI::finishRemotePlayer. When shown,
 * "Menu" selects row 0.
 *
 * @param visible  nonzero to show the option (On Tour bVisible)
 */
void cOVState_PAUSE_ONLINE_ERROR::setContinueOptionVisible(int visible)
{
    cUIThing* continueText = mpScreen->getObjectByHashName(GetHashValue32("Text_ContinueGame"));
    if (continueText != 0) {
        ((cUIText*)continueText)->setUnicodeStringByID(GetHashValue32("kT_OVRContinueRacing"));
        continueText->setStatic(visible ^ 1);
        continueText->setVisible(visible);
        continueText->mMiscData = eOptionContinue;
    }
    continueText = mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (continueText != 0 && visible) {
        ((cUIMenu*)continueText)->setSelectedByIndex(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setContinueHighLight__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
// A tARGB with EA's (A, R, G, B) constructor (ours has none).
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

/**
 * Highlights or unhighlights the Continue option of the online pause error overlay.
 *
 * Colours Text_ContinueGame white when @p on, else (1, 0, 0, 0), and shows the Continueps2X button and
 * ContinueButtonBack only when highlighted.
 *
 * @param on  nonzero to highlight
 */
void cOVState_PAUSE_ONLINE_ERROR::setContinueHighLight(bool on)
{
    cUIThing* continueText = mpScreen->getObjectByHashName(GetHashValue32("Text_ContinueGame"));
    cUIThing* buttonIcon = mpScreen->getObjectByHashName(GetHashValue32("Continueps2X"));
    cUIThing* buttonBack = mpScreen->getObjectByHashName(GetHashValue32("ContinueButtonBack"));
    if (on) {
        continueText->setColour(tARGBInit(1.0f, 1.0f, 1.0f, 1.0f));
    } else {
        continueText->setColour(tARGBInit(1.0f, 0.0f, 0.0f, 0.0f));
    }
    buttonIcon->setVisible(on);
    buttonBack->setVisible(on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", setCancelHighLight__27cOVState_PAUSE_ONLINE_ERRORb);
#ifdef SKIP_ASM
/**
 * Highlights or unhighlights the Cancel option of the online pause error overlay.
 *
 * Colours Text_CancelGame white when @p on, else (1, 0, 0, 0), and shows the Cancelps2X button and
 * CancelButtonBack only when highlighted.
 *
 * @param on  nonzero to highlight
 */
void cOVState_PAUSE_ONLINE_ERROR::setCancelHighLight(bool on)
{
    cUIThing* cancelText = mpScreen->getObjectByHashName(GetHashValue32("Text_CancelGame"));
    cUIThing* buttonIcon = mpScreen->getObjectByHashName(GetHashValue32("Cancelps2X"));
    cUIThing* buttonBack = mpScreen->getObjectByHashName(GetHashValue32("CancelButtonBack"));
    if (on) {
        cancelText->setColour(tARGBInit(1.0f, 1.0f, 1.0f, 1.0f));
    } else {
        cancelText->setColour(tARGBInit(1.0f, 0.0f, 0.0f, 0.0f));
    }
    buttonIcon->setVisible(on);
    buttonBack->setVisible(on);
}
#endif
