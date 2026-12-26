#include "pc_hook.h"
#include "common.h"
#include "be/beintmission.h"
#include "be/beintscore.h"
#include "ui/uitext.h"
#include "fe/ovstate.h"
#include "fe/ovstatemanager.h"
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
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "util/locale.h"
#include "fe/ovstatebigchallenge.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "fe/hudradar.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstatepreevent.h"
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
#include "ui/uiinput.h"
#include "fe/festaterewards.h"

#ifdef SKIP_ASM
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", onCreateScreen__15cOVState_REPLAY);
#ifdef SKIP_ASM
/**
 * Creates the replay overlay ("64replay"): hides the popup and help, shows the timeline toggle and sets the
 * camera name.
 *
 * When the replay was loaded from a save (cReplay Loaded), selects menu item 2 and hides and disables the
 * save
 * replay option.
 */
void cOVState_REPLAY::onCreateScreen()
{
    mHashName = GetHashValue32("64replay");
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("64replay"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mTimeLineHidden = 0;
    mShowPopupMenu = 0;
    hideObjSafe("ReplayMenuPopup");
    hideObjSafe("showhelp");
    if (mTimeLineHidden != 0) {
        hideObjSafe("hidetimeline");
        showObjSafe("showtimeline");
    } else {
        showObjSafe("hidetimeline");
        hideObjSafe("showtimeline");
    }
    mBottom_y = 245;
    mMinBottom_y = 245;
    mMaxBottom_y = 0x1E0;
    mBottom_ydiff = 0;
    setupCameraName();
    if (SSXApp->Game->Replay->Loaded != 0) {
        mLoaded = 1;
    } else {
        mLoaded = 0;
    }
    cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ReplayMenu"));
    *(int*)&obj->mAttrMenu |= 8;
    if (mLoaded != 0) {
        if (obj != 0) obj->setSelectedByIndex(2);
        cUIThing* saveReplayOption = mpScreen->getObjectByHashName(GetHashValue32("option_savereplay"));
        if (saveReplayOption != 0) {
            saveReplayOption->setVisible(0);
            saveReplayOption->setStatic(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", onWidgetCreate__15cOVState_REPLAYP8cUIThing);
#ifdef SKIP_ASM
/**
 * Tags the replay menu's items with their choice ids and hides Save Replay for a loaded replay.
 *
 * option_savereplay 0 (for a cReplay with Loaded set: setEnabled(0) at slot 6, setStatic(1) at slot 8, hidden),
 * option_exitreplay 1, option_continue 2.
 *
 * @param w  the widget being created
 */
void cOVState_REPLAY::onWidgetCreate(cUIThing* w)
{
    int id = w->mHashName;
    if (id == GetHashValue32("option_savereplay")) {
        w->mMiscData = 0;
        if (SSXApp->Game->Replay->Loaded != 0) {
            w->setEnabled(false);
            w->setStatic(1);
            w->setVisible(0);
        }
    } else {
        int id2 = w->mHashName;
        if (id2 == GetHashValue32("option_exitreplay")) {
            w->mMiscData = 1;
        } else {
            int id3 = w->mHashName;
            if (id3 == GetHashValue32("option_continue")) {
                w->mMiscData = 2;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", cOVState_REPLAY_onWidgetMenu);
#ifdef SKIP_ASM
#include "fakematch.h"

/**
 * Gives the replay menu's notifications 2-5 the 0x101 feedback while the menu is open; buttons get none.
 *
 * Cross and Triangle are handled in cOVState_REPLAY::onInputBegin instead.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event
 * @return 0x101 for events 2-5 while the menu is open (+0x9C), else 0
 */
// FAKEMATCH: register pin `register int r FM_REG("$2")` keeps the result in v0 (local-alloc gives v0 to the block-local temps first, so the plain r lands in a0 and is copied to v0 at the end); plain form 88.50%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" int cOVState_REPLAY_onWidgetMenu(cOVState_REPLAY* self, int pMenu, unsigned int key)
{
    register int result FM_REG("$2") = 0;
    if (self->mShowPopupMenu != 0) {
        if (key - 2 <= 3) {
            result = 257;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", onInputBegin__15cOVState_REPLAYP8cUIInput);
#ifdef SKIP_ASM
class cUIScreen;
int cInput_getState(void* self, int button) __asm__("cInput_getState__FPvi");


struct sMgr_20DF38 {
    char pad0[0x84];
    char* game;             // 0x84
    char pad88[0x28];
    void* pads[8];          // 0xB0
};
// Typed view of the game manager (the unit declares SSXApp as void*).
extern sMgr_20DF38* SSXApp_20DF38 __asm__("SSXApp");


static inline char* replay_20DF38() { return *(char**)(SSXApp_20DF38->game + 0x28); }

/**
 * Handles replay input before the menu does: slides the help panel, runs the replay menu, toggles the
 * timeline, and passes the rest to the replay transport.
 *
 * Input from a pad other than the replay's PadNum is swallowed. With the menu closed: ReplayMenuUp / Down
 * (202 / 203) set the panel speed to -4 / +4 (sound 2 when starting from an end or reversing), ReplayTimeLine
 * (204) toggles "top" and the timeline hints, and Start opens the menu (pause mode 2 pushed, +0x9C = 1).
 * With it open, Cross runs the selected item (0 save: overlay 0x12; 1 exit: close, "TransitionOut", and for a
 * loaded replay cGame_exit; 2 continue) and Triangle closes it; both pop the pause-mode stack. For a loaded
 * replay (+0xB4, copied from cReplay Loaded at create) Up on row 1 and Down on row 2 are swallowed, so the
 * hidden Save item is never reached.
 *
 * @param basePInput  the UI input (its pad number mPadNum)
 * @return true when handled here, false while the menu is open (the menu handles it), else cReplay::updateInput()'s result
 */
bool cOVState_REPLAY::onInputBegin(cUIInput* basePInput)
{
    cUIInput* pInput = basePInput;
    cUISoundInterface* snd = &gUISoundNull;
    if (mpEngine->mpSound != 0)
        snd = mpEngine->mpSound;
    if (pInput->mPadNum != *(int*)(replay_20DF38() + 0x28)) {
        return true;
    }
    if (mShowPopupMenu == 0 && cInput_getState(SSXApp_20DF38->pads[pInput->mPadNum], 202)) {
        if (mBottom_y == mMaxBottom_y || mBottom_ydiff == 4) {
            snd->playSound(2);
        }
        mBottom_ydiff = -4;
        return true;
    }
    if (mShowPopupMenu == 0 && cInput_getState(SSXApp_20DF38->pads[pInput->mPadNum], 203)) {
        if (mBottom_y == mMinBottom_y || mBottom_ydiff == -4) {
            snd->playSound(2);
        }
        mBottom_ydiff = 4;
        return true;
    }
    if (pInput->isStart() && mShowPopupMenu == 0) {
        snd->playSound(6);
        int n = cPauseState_StackIdx + 1;
        cPauseState_Stack[n] = 2;
        cPauseState_Flags = cPauseState_FlagsTable[2];
        cPauseState_StackIdx = n;
        mShowPopupMenu = 1;
        cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ReplayMenu"));
        *(int*)&obj->mAttrMenu &= ~8;
        return true;
    }
    if (mShowPopupMenu != 0 && pInput->isNext()) {
        snd->playSound(6);
        cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ReplayMenu"));
        switch (obj->mpSelected->mMiscData) {
        case 0:
            ((cReplay*)replay_20DF38())->stopReplay();
            cOVStateManager::triggerOverlay(kOVSTATE_SAVEREPLAY);
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            break;
        case 1: {
            mpEngine->mStateStack.pop(1);
            unsigned short frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
            if (frame != cUIScreen::kNoFrame) {
                mpScreen->playFrame(frame, 1);
            }
            ((cReplay*)replay_20DF38())->stopReplay();
            if (mLoaded == 0) {
                ((cReplay*)replay_20DF38())->startAutoReplay();
            }
            if (*(int*)(replay_20DF38() + 0x608) != 0) {
                ((cGame*)SSXApp_20DF38->game)->exit(0);
            }
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            break;
        }
        case 2:
            mShowPopupMenu = 0;
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            break;
        }
        return true;
    }
    if (mShowPopupMenu != 0 && pInput->isPrevious()) {
        snd->playSound(3);
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
        mShowPopupMenu = 0;
        cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ReplayMenu"));
        *(int*)&obj->mAttrMenu |= 8;
        return true;
    }
    if (mShowPopupMenu == 0 && cInput_getState(SSXApp_20DF38->pads[pInput->mPadNum], 204)) {
        snd->playSound(6);
        mTimeLineHidden ^= 1;
        if (mTimeLineHidden != 0) {
            hideObjSafe("top");
            hideObjSafe("hidetimeline");
            showObjSafe("showtimeline");
        } else {
            showObjSafe("top");
            showObjSafe("hidetimeline");
            hideObjSafe("showtimeline");
        }
        return true;
    }
    if (pInput->isUp()) {
        cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ReplayMenu"));
        if (((char*)obj) != 0 && mLoaded != 0 && obj->mScrollItemCurrent == 1) {
            return true;
        }
    } else if (pInput->isDown()) {
        cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("ReplayMenu"));
        if (((char*)obj) != 0 && mLoaded != 0 && obj->mScrollItemCurrent == 2) {
            return true;
        }
    }
    if (mShowPopupMenu != 0) {
        return false;
    }
    return ((cReplay*)replay_20DF38())->updateInput(false);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", onUpdate__15cOVState_REPLAY);
#ifdef SKIP_ASM
extern "C" void onUpdate__8cOVState(cOVState* self);
extern "C" void setupCameraName__15cOVState_REPLAY(cOVState_REPLAY* self);
extern "C" void setupTicker__15cOVState_REPLAY(cOVState_REPLAY* self);



/**
 * Updates the replay overlay: slides the help panel, shows the matching hints, and refreshes the camera name
 * and the progress ticker.
 *
 * After cOVState::onUpdate() the panel position (+0xA4) moves by the speed and stops at its ends (+0xAC /
 * +0xB0); "hidehelp" shows at the start, "showhelp" at the end, and "bottom" takes the position as its y.
 * "ReplayMenuPopup" shows while the menu is open, else the replay advances (cReplay::updateCameraSelect).
 *
 */
void cOVState_REPLAY::onUpdate()
{
    cOVState_REPLAY* self = this;
    self->cOVState::onUpdate();
    self->mBottom_y += self->mBottom_ydiff;
    if (self->mBottom_y <= self->mMinBottom_y) {
        self->mBottom_y = self->mMinBottom_y;
        self->mBottom_ydiff = 0;
    } else if (self->mBottom_y >= self->mMaxBottom_y) {
        self->mBottom_y = self->mMaxBottom_y;
        self->mBottom_ydiff = 0;
    }
    if (self->mBottom_y == self->mMinBottom_y) {
        self->showObjSafe("hidehelp");
        self->hideObjSafe("showhelp");
    } else if (self->mBottom_y == self->mMaxBottom_y) {
        self->hideObjSafe("hidehelp");
        self->showObjSafe("showhelp");
    } else {
        self->hideObjSafe("hidehelp");
        self->hideObjSafe("showhelp");
    }
    cUIThing* obj = (cUIThing*)((char*)self->mpScreen->getObjectByHashName(GetHashValue32("bottom")));
    t3Vector bottomPos = obj->mPosition;
    bottomPos.y = (float)self->mBottom_y;
    obj->mPosition = bottomPos;
    if (self->mShowPopupMenu != 0) {
        self->showObjSafe("ReplayMenuPopup");
    } else {
        self->hideObjSafe("ReplayMenuPopup");
    }
    if (self->mShowPopupMenu == 0) {
        SSXApp->Game->Replay->updateCameraSelect();
    }
    self->setupCameraName();
    self->setupTicker();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", setupCameraName__15cOVState_REPLAY);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct cUIText;
extern int64_t str_Web_cam[];
extern int64_t str_Manual_cam[];
extern int64_t str_Near_cam[];
extern int64_t str_Mid_cam[];
extern int64_t str_Far_cam[];

/**
 * Shows the name of the current replay camera in the "camera" text.
 *
 * By cReplay CurrentReplayCamIndex: Web-cam, Manual-cam, Near-cam, Mid-cam, Far-cam, then the fixed angles
 * 2:00, 10:00, 4:00 and 8:00 (each after "-  "); other indices print index + 1, which the % 9 cycling never
 * reaches.
 */
// Shows the name of the current replay camera.
void cOVState_REPLAY::setupCameraName()
{
    int64_t buf[2];
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("camera"));
    if (text == 0)
        return;
    unsigned int cam = (unsigned int)SSXApp->Game->Replay->CurrentReplayCamIndex;
    switch (cam) {
    case 0: __builtin_memcpy(buf, str_Web_cam, 11); break;
    case 1: __builtin_memcpy(buf, str_Manual_cam, 14); break;
    case 2: __builtin_memcpy(buf, str_Near_cam, 12); break;
    case 3: __builtin_memcpy(buf, str_Mid_cam, 11); break;
    case 4: __builtin_memcpy(buf, str_Far_cam, 11); break;
    case 5: __builtin_memcpy(buf, "-  2:00", 8); break;
    case 6: __builtin_memcpy(buf, "-  10:00", 9); break;
    case 7: __builtin_memcpy(buf, "-  4:00", 8); break;
    case 8: __builtin_memcpy(buf, "-  8:00", 8); break;
    default:
        sprintf((char*)buf, "%d", cam + 1);
        break;
    }
    text->setAsciiString((char*)buf);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", setupTicker__15cOVState_REPLAY);
#ifdef SKIP_ASM
/**
 * Moves the "percentcomplete" marker along the timeline to the playback position.
 *
 * x = 170 + 315 * PlaybackTick / EndRecordTick (0 when nothing was recorded).
 */
void cOVState_REPLAY::setupTicker()
{
    char* obj = (char*)mpScreen->getObjectByHashName(GetHashValue32("percentcomplete"));
    if (obj != 0) {
        t3Vector pos = *(t3Vector*)(obj + 0x44);
        cReplay* replay = SSXApp->Game->Replay;
        int total = replay->EndRecordTick;
        float frac;
        if (total > 0) {
            frac = (float)replay->PlaybackTick / (float)total;
        } else {
            frac = 0.0f;
        }
        pos.x = frac * 315.0f + 170.0f;
        *(t3Vector*)(obj + 0x44) = pos;
    }
}
#endif


//100%
INCLUDE_ASM("fe/ovstatereplay", onRender2D__8cOVState);
#ifdef SKIP_ASM
/**
 * Renders the overlay state's 2D layer with the shared UI-screen render routine cUIState::onRender2D().
 */
void cOVState::onRender2D()
{
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatereplay", onUpdate__8cOVState);
#ifdef SKIP_ASM
extern "C" void activatePauseMenu__5cGameb(void* game, int a);

/**
 * Updates the overlay state: calls cGame::activatePauseMenu(SSXApp->Game, 1), then the UI-screen update cUIState::onUpdate().
 */
void cOVState::onUpdate()
{
    activatePauseMenu__5cGameb(SSXApp->Game, 1);
    cUIState::onUpdate();
}
#endif
