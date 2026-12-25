#include "common.h"
#include "ui/uithing.h"
#include "ui/uiicon.h"
#include "ui/uitext.h"
#include "sound/ssxaudio.h"
#include "fe/festateaudiooptions.h"
#include "util/locale.h"
#include "be/beintoption.h"
#include "pc_hook.h"
#include "ui/uiengine.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/festatebigradio.h"
#include "main/all_in_one_main.h"
#include "sound/audiointerface.h"
#include "ui/uistate.h"
#include "ui/uimenu.h"

//100%
INCLUDE_ASM("fe/festateaudiooptions", __20cFEStateAudioOptionsP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Constructs the audio options state for one player.
 *
 * Clears the widget pointers, looks up the "checkbox" and "empty box" entries (cUITextureBank::getElementByHashname on the engine's
 * +0x58 table) shown in the mode boxes, and reads the player's character, the selected music mode
 * (cBERewardInterface::getRadioMode; going by the menu items' ids, probably 0 radio big, 1 request line, 2 big mountain, 3
 * playlist) and whether the playlist has any songs (on the host, a song pack's ticked song counts: pc/packmusic.cpp).
 *
 * @param engine   the UI engine
 * @param idx      player (user) number (On Tour userNum)
 * @param inStore  nonzero when opened from the store (+0x74)
 */
cFEStateAudioOptions::cFEStateAudioOptions(cUIEngine* engine, signed char idx, int inStore) : cFEState(engine)
{
    mHashName = 0x10;
    mUserNum = idx;
    cFECustom* feCustom = (cFECustom*)mpEngine->mpCustom;
    if (feCustom != 0) {
        mCtrlBits = feCustom->getPlayerCtrlMask(idx);
    }
    mpHelpText = 0;
    mpEditRequestOption = 0;
    mpRequestLineOption = 0;
    mpPlaylistOption = 0;
    for (int i = 3; i >= 0; i--) {
        ((int*)(&mpChecks[0]))[i] = 0;
    }
    mInStore = inStore;
    cUIEngine* engineObj = mpEngine;
    int hash = GetHashValue32("checkbox");
    mpCheckBox = (cTextureElement*)engineObj->mTextureBank.getElementByHashname(hash);
    cUIEngine* engineObj2 = mpEngine;
    int emptyBoxHash = GetHashValue32("empty box");
    mpEmptyBox = (cTextureElement*)engineObj2->mTextureBank.getElementByHashname(emptyBoxHash);
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
    cBERewardInterface* ri = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    mRadioMode = ri->getRadioMode(mUserNum, mCharID);
    mCreatedRequestList = ri->getNumSongsInPlayList(mUserNum, mCharID) > 0;
    PC_HOOK(music_playlist_created, &mCreatedRequestList); // PC: the packs' ticked songs count (pc/packmusic.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onCreateScreen__20cFEStateAudioOptions);
#ifdef SKIP_ASM
/**
 * Opens the audio options screen: the PDA version ("142audio_pda") in game, otherwise "140audio".
 *
 * In game it tells the "hud" state handleEvent(3, 0); in the front end it calls
 * cSSXAudio::SetFrontEndMusicMode(cAudioInterface::bxAudio(), 4).
 * The new screen is kept at +0x40 and starts at frame 0.
 */
void cFEStateAudioOptions::onCreateScreen()
{
    char* name;
    if ((void*)SSXApp->Game != 0) {
        name = "142audio_pda";
        cUIState* obj = (cUIState*)mpEngine->mStateStack.findState(GetHashValue32("hud"));
        if (obj != 0) {
            obj->handleEvent(3, 0);
        }
    } else {
        name = "140audio";
        cAudioInterface::bxAudio()->SetFrontEndMusicMode(4);
    }
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32(name), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onDestroyScreen__20cFEStateAudioOptions);
#ifdef SKIP_ASM
/**
 * Closes the audio options screen; in game it first tells the "hud" state handleEvent(4, 0).
 */
void cFEStateAudioOptions::onDestroyScreen()
{
    if ((void*)SSXApp->Game != 0) {
        cUIState* obj = (cUIState*)mpEngine->mStateStack.findState(GetHashValue32("hud"));
        if (obj != 0) {
            obj->handleEvent(4, 0);
        }
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onGainTransition__20cFEStateAudioOptionsb);
#ifdef SKIP_ASM
/**
 * On the first transition with an empty playlist, hides the options that need songs.
 *
 * Hides "request line", "playlist", the "2box" and "3box" ticks and, unless opened from the store, "edit
 * req".
 *
 * @param bFirstTime  nonzero on the state's first transition
 * @return always 0
 */
bool cFEStateAudioOptions::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0 && mCreatedRequestList == 0) {
        mpRequestLineOption->setVisible(0);
        mpPlaylistOption->setVisible(0);
        mpChecks[1]->setVisible(0);
        mpChecks[3]->setVisible(0);
        if (mInStore == 0) {
            mpEditRequestOption->setVisible(0);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onGainFocus__20cFEStateAudioOptionsP8cUIState);
#ifdef SKIP_ASM
/**
 * When the playlist is empty, shows the song options but greyed out and disabled.
 *
 * "request line", "playlist" and (unless in the store) "edit req" are made visible, switched to the disabled
 * colour and disabled; the "2box" and "3box" ticks are made visible and coloured with gDisableColour. Then
 * runs cFEState::onGainFocus().
 *
 * @param pPrevState  the state that had focus before (On Tour cUIState*)
 */
void cFEStateAudioOptions::onGainFocus(cUIState* pPrevState)
{
    if (mCreatedRequestList == 0) {
        mpRequestLineOption->setVisible(1);
        mpChecks[1]->setVisible(1);
        mpEditRequestOption->setVisible(1);
        mpPlaylistOption->setVisible(1);
        mpChecks[3]->setVisible(1);
        mpRequestLineOption->setUseDisabledColour(true);
        mpRequestLineOption->setEnabled(false);
        mpChecks[1]->setColour(gDisableColour);
        mpPlaylistOption->setUseDisabledColour(true);
        mpPlaylistOption->setEnabled(false);
        mpChecks[3]->setColour(gDisableColour);
        if (mInStore == 0) {
            mpEditRequestOption->setUseDisabledColour(true);
            mpEditRequestOption->setEnabled(false);
        }
    }
    cFEState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onWidgetCreate__20cFEStateAudioOptionsP8cUIThing);
#ifdef SKIP_ASM
static inline void SetText_6540(void* vw, int text)
{
    cUIIcon* w = (cUIIcon*)vw;
    w->mTextureID = -1;
    w->mpTextureElem = (const cTextureElement*)text;
}

/**
 * Binds the audio options' widgets: the four music-mode boxes, coloured by the current mode, and the menu
 * entries.
 *
 * The entries are numbered 0 radio big, 1 request line, 2 big mountain, 3 playlist and 4 edit requests. The
 * "2box"
 * test appears twice; the second is unreachable.
 *
 * @param w  the widget being created
 */
void cFEStateAudioOptions::onWidgetCreate(cUIThing* w)
{
    int id = w->mHashName;
    if (id == GetHashValue32("0box"))
    {
        mpChecks[0] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_RADIO)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32("1box"))
    {
        mpChecks[2] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_MOUNTAIN)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32("2box"))
    {
        mpChecks[1] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_REQUESTLINE)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32("2box"))
    {
        mpChecks[1] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_REQUESTLINE)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32("3box"))
    {
        mpChecks[3] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_PLAYLIST)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32("radio big"))
    {
        w->mMiscData = 0;
    }
    else if (id == GetHashValue32("big mountain"))
    {
        w->mMiscData = 2;
    }
    else if (id == GetHashValue32("request line"))
    {
        mpRequestLineOption = (cUIText*)((void*)w);
        w->mMiscData = 1;
    }
    else if (id == GetHashValue32("edit req"))
    {
        mpEditRequestOption = (cUIText*)((void*)w);
        w->mMiscData = 4;
    }
    else if (id == GetHashValue32("playlist"))
    {
        mpPlaylistOption = (cUIText*)((void*)w);
        w->mMiscData = 3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onWidgetEvent__20cFEStateAudioOptionsP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;

static inline int online_AOWE()
{
    return (int)SSXApp->Game;
}

// Shows a texture-bank element on a mode's check icon (cUIIcon::setElement's stores: no texture id, the element).
static inline void showCheck_AOWE(cUIIcon* check, cTextureElement* elem)
{
    check->mTextureID = -1;
    check->mpTextureElem = elem;
}

static inline void setText_AOWE(cUIText* t, char* str)
{
    t->setUnicodeStringByID(GetHashValue32(str));
}

static inline void applyMode_AOWE(cFEStateAudioOptions* state)
{
    ((cBERewardInterface*)cBE::getBE()->getInterface(0xD))->setRadioMode(
            state->mUserNum, state->mCharID, state->mRadioMode);
    cAudioInterface::bxAudio()->SetRadioMode(state->mRadioMode);
}

/**
 * Handles the audio options menu: select a music mode, open the request-line editor, leave, or show help
 * text.
 *
 * Selecting a mode moves the check box (mpCheckBox on the new mode's icon, mpEmptyBox on the old one) and stores it
 * (per player in the reward interface, and in the audio system); the request-line and playlist modes need a custom
 * list (mCreatedRequestList). Entry kRowEditRequests opens a cFEStateRequestLine. Leaving stores the mode too and goes
 * to the custom interface's previous state (popped in game). Highlight help depends on whether a list exists and
 * whether this is the in-game pause menu; in game only the highlighted request option, and only while it has no list,
 * stays enabled (cUIThing::setEnabled).
 *
 * @param w  the menu entry (its id in mMiscData), or 0
 * @param event  widget event number (On Tour Event)
 */
void cFEStateAudioOptions::onWidgetEvent(cUIThing* w, unsigned int event)
{
    if (w == 0)
        return;
    switch (event) {
    case cUIState::kONNEXT: {
        int idx = w->mMiscData;
        if (idx != kRADIOMODE_RADIO && idx != kRADIOMODE_MOUNTAIN) {
            if (idx != kRADIOMODE_REQUESTLINE && idx != kRADIOMODE_PLAYLIST)
                goto other;
            if (mCreatedRequestList == 0)
                return;
        }
        showCheck_AOWE(mpChecks[mRadioMode], mpEmptyBox);
        mRadioMode = w->mMiscData;
        showCheck_AOWE(mpChecks[mRadioMode], mpCheckBox);
        applyMode_AOWE(this);
        break;
    other:
        if (idx != cFEStateAudioOptions::kRowEditRequests)
            return;
        if (mInStore == 0 && mCreatedRequestList == 0)
            return;
        cFEStateRequestLine* popup = (cFEStateRequestLine*)cFEStateRequestLine_cFEStateRequestLine(
                (cFEStateRequestLine*)cMemMan_alloc(sizeof(cFEStateRequestLine), "cFEStateRequestLine", 0, 0),
                mpEngine, mUserNum, mInStore);
        if (online_AOWE()) {
            popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x100;
            mpEngine->mStateStack.pushSpecial(popup, false, false);
        } else {
            mpEngine->mStateStack.push(popup);
        }
        break;
    }
    case cUIState::kONPREV:
        applyMode_AOWE(this);
        if (online_AOWE()) {
            mpEngine->mStateStack.pop(1);
        } else {
            cUIState* nextState = mpEngine->mpCustom->getPrevState(this, w->mMiscData);
            if (nextState != 0)
                mpEngine->mStateStack.push(nextState);
        }
        break;
    case cUIState::kONGAINFOCUS: {
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext"));
        if (text == 0)
            return;
        bool isOnline = false;
        bool toggle2Enabled = false;
        bool toggle1Enabled = false;
        switch (w->mMiscData) {
        case kRADIOMODE_RADIO:
            setText_AOWE(text, "kT_HELPAUDIORadioBig");
            break;
        case kRADIOMODE_MOUNTAIN:
            setText_AOWE(text, "kT_HELPAUDIOBMA");
            break;
        case kRADIOMODE_REQUESTLINE:
            if (mCreatedRequestList == 0) {
                toggle1Enabled = online_AOWE();
                if (online_AOWE())
                    setText_AOWE(text, "kT_HELPAUDIOCreateInLodge");
                else if (mInStore == 0)
                    setText_AOWE(text, "kT_HELPAUDIOCreateInCTM");
                else
                    setText_AOWE(text, "kT_HELPAUDIOCreate");
            } else
                setText_AOWE(text, "kT_FEHELPCustPlayDJ");
            break;
        case kRADIOMODE_PLAYLIST:
            if (mCreatedRequestList == 0) {
                toggle2Enabled = online_AOWE();
                if (online_AOWE())
                    setText_AOWE(text, "kT_HELPAUDIOCreateInLodge");
                else if (mInStore == 0)
                    setText_AOWE(text, "kT_HELPAUDIOCreateInCTM");
                else
                    setText_AOWE(text, "kT_HELPAUDIOCreate");
            } else
                setText_AOWE(text, "kT_FEHELPCustPlayNoDJ");
            break;
        case cFEStateAudioOptions::kRowEditRequests:
            if (mInStore == 0 && mCreatedRequestList == 0) {
                isOnline = online_AOWE();
                if (online_AOWE())
                    setText_AOWE(text, "kT_HELPAUDIOCreateInLodge");
                else
                    setText_AOWE(text, "kT_HELPAUDIOCreateInCTM");
            } else
                setText_AOWE(text, "kT_HELPAUDIOEditReq");
            break;
        }
        if (online_AOWE()) {
            mpEditRequestOption->setEnabled(isOnline);
            mpRequestLineOption->setEnabled(toggle1Enabled);
            mpPlaylistOption->setEnabled(toggle2Enabled);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", onWidgetMenu__20cFEStateAudioOptionsP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Refuses kONNEXT on the request-line, big-mountain or edit entries when they are unavailable, and blocks
 * kONOPTION and kONMISC.
 *
 * @param pMenu  the menu
 * @param Event  menu event number
 * @param index  the menu item index
 * @return 0x10 for a refused kONNEXT, 0 for kONOPTION and kONMISC, otherwise 0x101
 */
int cFEStateAudioOptions::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    if (Event == cUIMenu::kONNEXT && (index == 2 || index == 3 || index == 4)) {
        if (index == 2 && mCreatedRequestList == 0) {
            goto ok;
        }
        if (index == 3 && mCreatedRequestList == 0) {
            goto ok;
        }
        if (index == 4 && mInStore == 0 && mCreatedRequestList == 0) {
        ok:
            return 0x10;
        }
    } else if (Event == cUIMenu::kONOPTION || Event == cUIMenu::kONMISC) {
        return 0;
    }
    return 257;
}
#endif
