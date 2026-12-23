#include "vtable.h"
#include "common.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"
#include "be/beinterface.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "main/gamestate.h"
#include "ui/uiengine.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "ui/uistate.h"
#include "be/beintnewrace.h"
#include "fe/ovstateheat.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "online/lobbyman.h"
#include "main/gamemode.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ui/uitext.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "ui/uislider.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "main/gameviewman.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "pc_hook.h"
#if !RETAIL_VTABLES
// Host build: the classes constructed and the game's tagged operator new (cMemMan_alloc) for the new-expressions
// below; the PS2 build calls the constructors by their C names.
#include "fe/ovstateprofile.h"
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int idx);
extern "C" int cUIListBox_getEntryByData(void* box, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* box, unsigned char sel);
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_ApplyMusicVolume(void* snd, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* snd, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* snd, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* snd, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* snd, int v);
extern "C" void cVoipMan_getVoiceLevel(void* self, int* a, int* b);
extern "C" void cVoipMan_turnVoiceOff(void* self);
extern "C" void cVoipMan_turnVoiceOn(void* self);
extern void* VoipMan;
extern char str_37beoptions[];
extern char str_kT_CMNHUDFull[];
extern char str_kT_CMNHUDMinimal[];
extern char str_kT_CMNHUDNone_b[];
extern char str_kT_OVRCMNNear[];
extern char str_kT_OVRCMNMid[];
extern char str_kT_OVRCMNFar[];
extern char str_camera_select[];
extern char str_kT_CMNCameraVar[];
extern char str_camera_2_select[];
extern char str_kT_CMNOff_b[];
extern char str_kT_CMNOn_b[];
extern char str_EATalkPair[];
extern char str_EATalksl[];
extern char str_0lb[];
extern char str_1lb_b[];
extern char str_2lb_b[];
extern char str_4sl_b[];
extern char str_5sl[];
extern char str_6sl[];
extern char str_7lb_b[];
extern char str_8lb[];
extern char str_EATalk[];

// The pause-options settings word (same layout as cOVState_PAUSE_OPTIONS_onWidgetEvent's view). Member names are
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

extern tARGB gStaticColour_PO __asm__("gStaticColour");

struct sVE_PO {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

// Looks up a localized string by the hash of its name.
static inline unsigned short* getString_PO(char* name)
{
    cFELocale* loc = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVE_PO* vt = (sVE_PO*)VPTR_OF(cUILocaleInterface, loc);
    void* thisp = vthis(loc, vt[4]);
    return vt[4].fn(thisp, GetHashValue32(name));
#else
    return loc->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

static inline cUIThing* find_PO(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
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
        cUIText_setUnicodeString(obj, text);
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
 * voice slider (0..10) is loaded from cVoipMan_getVoiceLevel's level / 10, calling cVoipMan_turnVoiceOff below level 10, else
 * cVoipMan_turnVoiceOn (probably voice off / on); otherwise EATalk is hidden and made static in its static colour.
 * setStatic / setUseStaticColour are vtable slots 8 / 25 (cUIThing_setStatic / cUIText_setUseStaticColour).
 */
void cOVState_PAUSE_OPTIONS::onCreateScreen()
{
    unsigned char sel;
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_37beoptions), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cOVState_onCreateScreen(this);
    cBE_getInterface_Fv(cBE_getBE(), 4);    // the options interface (its getOptions reads the static block)
    {
        void* w = find_PO(this, str_0lb);
        if (w != 0) {
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNHUDFull), 0);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNHUDMinimal), 1);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNHUDNone_b), 2);
            if (cUIListBox_getEntryByData(w, Options_PO().iHUDDetail, &sel))
                cUIListBox_setCurrentEntryByIndex(w, sel);
        }
    }
    {
        void* w = find_PO(this, str_1lb_b);
        if (w != 0) {
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_OVRCMNNear), 0x3C);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_OVRCMNMid), 61);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_OVRCMNFar), 0x3E);
            cCamera* camera = views_PO()->PlayerCamera[0];
            if (cUIListBox_getEntryByData(w, camera->ChaseController->LatestAlgoType, &sel))
                cUIListBox_setCurrentEntryByIndex(w, sel);
            void* cameraLabel = find_PO(this, str_camera_select);
            if (cameraLabel != 0) {
                setFormatted_PO(cameraLabel, str_kT_CMNCameraVar, 1);
            }
        }
    }
    {
        void* w = find_PO(this, str_2lb_b);
        if (w != 0) {
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_OVRCMNNear), 0x3C);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_OVRCMNMid), 61);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_OVRCMNFar), 0x3E);
            cGameViewMan* views = views_PO();
            if (views->m_uiNumView >= 2) {
                cCamera* camera = views->PlayerCamera[1];
                if (cUIListBox_getEntryByData(w, camera->ChaseController->LatestAlgoType, &sel))
                    cUIListBox_setCurrentEntryByIndex(w, sel);
            }
            void* cameraLabel = find_PO(this, str_camera_2_select);
            if (cameraLabel != 0) {
                setFormatted_PO(cameraLabel, str_kT_CMNCameraVar, 2);
            }
        }
    }
    {
        cUISlider* w = (cUISlider*)find_PO(this, str_4sl_b);
        if (w != 0) {
            w->mNumValues = 12;
            w->mValue = Options_PO().iRadioBigVolume;
            cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), Cfg_PO().iRadioBigVolume);
        }
    }
    {
        cUISlider* w = (cUISlider*)find_PO(this, str_5sl);
        if (w != 0) {
            w->mNumValues = 12;
            w->mValue = Options_PO().iSFXVolume;
            cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), Cfg_PO().iSFXVolume);
        }
    }
    {
        cUISlider* w = (cUISlider*)find_PO(this, str_6sl);
        if (w != 0) {
            w->mNumValues = 12;
            w->mValue = Options_PO().iCharVolume;
            cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), Cfg_PO().iCharVolume);
        }
    }
    {
        void* w = find_PO(this, str_7lb_b);
        if (w != 0) {
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNOff_b), 0);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNOn_b), 1);
            unsigned char sel2;
            if (cUIListBox_getEntryByData(w, Options_PO().iUseDJSpeech, &sel2))
                cUIListBox_setCurrentEntryByIndex(w, sel2);
            cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), Cfg_PO().iUseDJSpeech != 0);
        }
    }
    {
        void* w = find_PO(this, str_8lb);
        if (w != 0) {
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNOff_b), 0);
            cUIListBox_addEntryByStringID(w, GetHashValue32(str_kT_CMNOn_b), 1);
            unsigned char sel3;
            if (cUIListBox_getEntryByData(w, Options_PO().iUseArcadeSFX, &sel3))
                cUIListBox_setCurrentEntryByIndex(w, sel3);
            cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), Cfg_PO().iUseArcadeSFX != 0);
        }
    }
    cUIThing* eaTalkPair = find_PO(this, str_EATalkPair);
    if (eaTalkPair != 0) {
        eaTalkPair->setVisible(0);
        eaTalkPair->setStatic(1);
    }
    cBE_getInterface_Fv(SSXApp->BE, 7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        cUIThing* talkPair = find_PO(this, str_EATalkPair);
        cUIThing* talkItem = find_PO(this, str_EATalk);
        // "EATalksl" is the chat volume slider, like the screen's other "<n>sl" widgets
        cUISlider* talkSlider = static_cast<cUISlider*>(find_PO(this, str_EATalksl));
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
            cVoipMan_getVoiceLevel(VoipMan, &level, &max);
            talkSlider->mValue = level / 10;
            if (level < 10) {
                cVoipMan_turnVoiceOff(VoipMan);
            } else {
                cVoipMan_turnVoiceOn(VoipMan);
            }
        }
    } else {
        // "EATalk" is the chat item's text (cUIText's static colour and setUseStaticColour)
        cUIText* eaTalk = static_cast<cUIText*>(find_PO(this, str_EATalk));
        if (eaTalk != 0) {
            eaTalk->setUseStaticColour(1);
            eaTalk->mStaticColour = gStaticColour_PO;
            eaTalk->setStatic(1);
            eaTalk->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onPreRender2D);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void DisableTextWidget(void* obj);
extern char str_2_b[];
extern char str_camera_2_select[];
extern char str_2lb_b[];
extern char str_save[];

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
    cBE_getInterface_Fv(cBE_getBE(), 0);
    cBE_getInterface_Fv(SSXApp->BE, 7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 || !isField_FA100((signed char*)&cBENewRaceInterface_newRace, 73, 2)) {
        cUIThing* pair2 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_2_b));
        if (pair2 != 0) {
            pair2->setStatic(1);
        }
        void* camSelect2 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_camera_2_select));
        if (camSelect2 != 0) {
            DisableTextWidget(camSelect2);
        }
        void* label2 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_2lb_b));
        if (label2 != 0) {
            DisableTextWidget(label2);
        }
    }
    if (!isField_FA100((signed char*)&cBENewRaceInterface_newRace, 72, 4)) {
        void* saveItem = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_save));
        if (saveItem != 0) {
            DisableTextWidget(saveItem);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cOVState_PROFILE_cOVState_PROFILE(void* self, void* engine, unsigned char a2, int a3);
extern "C" void cUIStateStack_pop(void* self, int a1);
extern "C" int cUIListBox_getCurrentEntryData(void* obj);
extern "C" void cChaseCameraController_switchCamera_UserChange(void* a0, int a1, void* a2);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_ApplyMusicVolume(void* snd, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* snd, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* snd, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* snd, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* snd, int v);
extern "C" void cVoipMan_getVoiceLevel(void* self, int* a, int* b);
extern "C" void cVoipMan_setVoiceLevel(void* self, int a, int b);
extern "C" void cVoipMan_turnVoiceOff(void* self);
extern "C" void cVoipMan_turnVoiceOn(void* self);
extern void* VoipMan;
extern char str_EATalksl[];
extern char str_Save_Profile[];
extern char str_0lb[];
extern char str_1lb_b[];
extern char str_2lb_b[];
extern char str_4sl_b[];
extern char str_5sl[];
extern char str_6sl[];
extern char str_7lb_b[];
extern char str_8lb[];
extern char str_save[];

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
 * Cross (kONNEXT) on "save" pushes a new 0x27C-byte "Save Profile" state (cOVState_PROFILE_cOVState_PROFILE, kind 0x2A)
 * as a special state; Triangle (kONPREV) closes this state (cUIStateStack_pop).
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
    cBEOptionInterface_A238* iface = (cBEOptionInterface_A238*)cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (msg) {
    case cUIState::kONNEXT:
        if (IsId_A238(obj, str_save)) {
            cUIEngine* stack = SSXApp->Game->UI;
#if RETAIL_VTABLES
            cUIState* st = (cUIState*)cOVState_PROFILE_cOVState_PROFILE(cMemMan_alloc(636, str_Save_Profile, 0x100, 0),
                                                                        mpEngine,
                                                                        (unsigned char)mCurrentCtrl, 42);
#else
            cUIState* st = new (str_Save_Profile, 0x100, 0) cOVState_PROFILE(mpEngine, (unsigned char)mCurrentCtrl, 42);
#endif /* RETAIL_VTABLES */
            st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100;
            stack->mStateStack.pushSpecial(st, 0, 0);
        }
        break;
    case cUIState::kONPREV:
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
        break;
    case cUIState::kONCHANGE:
        if (IsId_A238(obj, str_0lb)) {
            cBEOptionInterface_mOption_A238.iHUDDetail = ((cUIListBox*)obj)->mCurrentEntry;
        } else if (IsId_A238(obj, str_1lb_b)) {
            int on = cUIListBox_getCurrentEntryData(obj);
            cCamera* camera = Camera_A238(0);
            cChaseCameraController_switchCamera_UserChange(camera->ChaseController, on, camera);
        } else if (IsId_A238(obj, str_2lb_b)) {
            int on = cUIListBox_getCurrentEntryData(obj);
            cCamera* camera = Camera_A238(1);
            cChaseCameraController_switchCamera_UserChange(camera->ChaseController, on, camera);
        } else if (IsId_A238(obj, str_4sl_b)) {
            SetRadioBigVolume_A238(((cUISlider*)obj)->mValue);
            cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), iface->getOptions().iRadioBigVolume);
        } else if (IsId_A238(obj, str_5sl)) {
            SetSFXVolume_A238(((cUISlider*)obj)->mValue);
            cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), iface->getOptions().iSFXVolume);
        } else if (IsId_A238(obj, str_6sl)) {
            SetCharVolume_A238(((cUISlider*)obj)->mValue);
            cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), iface->getOptions().iCharVolume);
        } else if (IsId_A238(obj, str_7lb_b)) {
            cBEOptionInterface_mOption_A238.iUseDJSpeech = cUIListBox_getCurrentEntryData(obj) != 0;
            cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), iface->getOptions().iUseDJSpeech != 0);
        } else if (IsId_A238(obj, str_8lb)) {
            cBEOptionInterface_mOption_A238.iUseArcadeSFX = cUIListBox_getCurrentEntryData(obj) != 0;
            cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), iface->getOptions().iUseArcadeSFX != 0);
        }
        cBE_getInterface_Fv(SSXApp->BE, 7);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && IsId_A238(obj, str_EATalksl)) {
            int level;
            int max;
            cVoipMan_getVoiceLevel(VoipMan, &level, &max);
            level = ((cUISlider*)obj)->mValue * 10;
            cVoipMan_setVoiceLevel(VoipMan, level, max);
            if (level < 10) {
                cVoipMan_turnVoiceOff(VoipMan);
            } else {
                cVoipMan_turnVoiceOn(VoipMan);
            }
        }
        iface->submit();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onUpdate);
#ifdef SKIP_ASM
struct cUIScreen;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" void* cOVState_onUpdate(void* self);
extern "C" void cUIStateStack_pop(void* self, int a1);
extern char str_TransitionOut_b[];

/**
 * Closes the in-game options when an online pause or overlay timeout runs out.
 *
 * After cOVState_onUpdate(), if a cGameComm exists and its mPauseTimeout or mOverlayTimeout is 0, plays the
 * screen's "TransitionOut" frame and closes the state (cUIStateStack_pop).
 */
void cOVState_PAUSE_OPTIONS::onUpdate()
{
    cOVState_onUpdate(this);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        int ok = gameComm->mPauseTimeout == 0 || gameComm->mOverlayTimeout == 0;
        if (ok) {
            int frame = mpScreen->getFrameByLabel(GetHashValue32(str_TransitionOut_b));
            if (frame != cUIScreen::kNoFrame) {
                cUIScreen_playFrame(mpScreen, (unsigned short)frame, 1);
            }
            cUIStateStack_pop(&mpEngine->mStateStack, 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onWidgetMenu);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cList_getByIndex(void* list, int index);
extern char str_save[];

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
        int id = ((cUIThing*)cList_getByIndex(&menu->mList, index))->mHashName;
        if (id == GetHashValue32(str_save)) {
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
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onWidgetListBox);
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
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_OPTIONS_onWidgetPair);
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
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_enableCancelButton(cOVState_PAUSE_ONLINE_ERROR* self, bool on);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_setContinueOptionVisible(cOVState_PAUSE_ONLINE_ERROR* self, int visible);
extern "C" void cGameComm_startServerPing(void* self, int a1, int a2);
extern char str_265InGameError[];
extern char str_SubTitle[];
extern char str_kT_OVROnlineError[];
extern char str_TextError[];
extern char str_kT_POPUPCMNExcessiveDelay[];
extern char str_kT_POPUPCMNCheatDetected[];
extern char str_kT_POPUPCMNConnectionLost_b[];
extern char str_kT_POPUPCMNOpponentQuit[];
extern char str_Text_CancelGame[];
extern char str_kT_BTNOK_b[];
extern char str_kT_OVRCancelEvent[];
extern char str_Cancelps2X[];
extern char str_Continueps2X[];
extern char str_CancelButtonBack[];
extern char str_ContinueButtonBack[];
extern char str_TextInfo[];
extern char str_kT_PauseErrorCheckingServer[];

/**
 * Builds the online-error pause screen ("265InGameError"), picks the error text and starts checking the
 * server.
 *
 * TextError (word-wrapped) explains the cGameComm error: this machine's mCheating[0] kCheatDiscTrayOpened ..
 * kCheatTooManyUnplugs gives ExcessiveDelay and other values CheatDetected; the peer's mCheating[1], or no flag at all,
 * ConnectionLost; mRemoteEndGame or mRemoteDisconnected OpponentQuit. Every case but the first clears
 * mbShouldDisplayAuxInfo, the flag that gates the ping texts. TextError's attribute bit 0x80 (mAttr) is set.
 * Text_CancelGame reads kT_BTNOK after the local finish, else kT_OVRCancelEvent (choice 0); it, the four button
 * graphics and the continue option start hidden. With a cGameComm it pings the lobby server for 3 s (cGameComm_startServerPing),
 * stores the start time in miStartPingTick, hides Cancel (cOVState_PAUSE_ONLINE_ERROR_enableCancelButton) and shows
 * kT_PauseErrorCheckingServer; without one it shows Cancel. The TextError branch reads cGameComm_mGameComm before that
 * null check.
 */
void cOVState_PAUSE_ONLINE_ERROR::onCreateScreen()
{
    void* eng = mpEngine;
    void* scr = cUIEngine_addScreenByHashName(eng, this, GetHashValue32(str_265InGameError), 0);
    mpScreen = (cUIScreen*)scr;
    if (scr != 0) {
        cUIScreen_playFrame(scr, 0, 0);
    }
    cOVState_onCreateScreen(this);
    cUIText* subTitle = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_SubTitle));
    if (subTitle != 0) {
        subTitle->setUnicodeStringByID(GetHashValue32(str_kT_OVROnlineError));
    }
    cUIText* errorText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextError));
    if (errorText != 0) {
        errorText->setVisible(1);
        cGameComm* gameComm = cGameComm_mGameComm;
        errorText->mAttr.mWrap = true;
        int localCheating = gameComm->mCheating[0];
        int one = 1;
        if (localCheating != 0) {
            if (localCheating == one) {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNExcessiveDelay));
            } else if (localCheating == cGameComm::kCheatTooManyPauses) {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNExcessiveDelay));
            } else if (localCheating == cGameComm::kCheatTooManyUnplugs) {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNExcessiveDelay));
            } else {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNCheatDetected));
            }
        } else if (gameComm->mCheating[1] != 0) {
            mbShouldDisplayAuxInfo = 0;
            int peerCheating = gameComm->mCheating[1];
            if (peerCheating == one) {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNConnectionLost_b));
            } else if (peerCheating == cGameComm::kCheatTooManyPauses) {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNConnectionLost_b));
            } else if (peerCheating == cGameComm::kCheatTooManyUnplugs) {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNConnectionLost_b));
            } else {
                errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNConnectionLost_b));
            }
        } else if (gameComm->mRemoteEndGame != 0) {
            errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNOpponentQuit));
            mbShouldDisplayAuxInfo = 0;
        } else if (gameComm->mRemoteDisconnected != 0) {
            mbShouldDisplayAuxInfo = 0;
            errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNOpponentQuit));
        } else {
            mbShouldDisplayAuxInfo = 0;
            errorText->setUnicodeStringByID(GetHashValue32(str_kT_POPUPCMNConnectionLost_b));
        }
        cUIText* widget = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Text_CancelGame));
        if (widget != 0) {
            if (cGameComm_mGameComm->mLocalFinishedRace != 0) {
                widget->setUnicodeStringByID(GetHashValue32(str_kT_BTNOK_b));
            } else {
                widget->setUnicodeStringByID(GetHashValue32(str_kT_OVRCancelEvent));
            }
            widget->setVisible(0);
            widget->mMiscData = 0;
        }
        widget = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Cancelps2X));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Continueps2X));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_CancelButtonBack));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ContinueButtonBack));
        if (widget != 0) {
            widget->setVisible(0);
        }
        setContinueOptionVisible(0);
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm_startServerPing(cGameComm_mGameComm, LobbyMan_mLobbyMan->mServerAddr, 3);
        miStartPingTick = (unsigned int)(cAppMan_TheAppMan->TimerTick);
        enableCancelButton(0);
        cUIText* infoText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextInfo));
        if (infoText != 0) {
            infoText->setUnicodeStringByID(GetHashValue32(str_kT_PauseErrorCheckingServer));
        }
    } else {
        enableCancelButton(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the online-error pause overlay's gain transition at once.
 *
 * The state stack update cUIStateStack_updateLoop() ends a state's gain transition once this returns true.
 *
 * @return always true (transition finished)
 */
bool cOVState_PAUSE_ONLINE_ERROR::onGainTransition(int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_onUpdate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void* cOVState_onUpdate(void* self);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_enableCancelButton(cOVState_PAUSE_ONLINE_ERROR* self, bool on);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_displayPingTimedOut(cOVState_PAUSE_ONLINE_ERROR* self);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_displayPingReceived(cOVState_PAUSE_ONLINE_ERROR* self);
extern char str_TextInfo[];

/**
 * Per-frame update of the online error overlay: reports the result of the connection ping once it is known.
 *
 * Calls cOVState_onUpdate(). While a ping is pending (+0x9C) and cGameComm_mGameComm exists: if its timer (mPingTimer)
 * has run out with no reply (mPingReceived == 0), it clears the comm's mPingResult and shows the timed-out message
 * (cOVState_PAUSE_ONLINE_ERROR_displayPingTimedOut()). If a reply came, it shows the received message
 * (cOVState_PAUSE_ONLINE_ERROR_displayPingReceived()) when a race is in progress, the local rider has not finished and
 * mCheating[0] is clear, else it hides the "TextInfo" object. In both cases it then calls cOVState_PAUSE_ONLINE_ERROR_enableCancelButton(self, 1)
 * and clears +0x9C; with no reply and time left it waits.
 */
void cOVState_PAUSE_ONLINE_ERROR::onUpdate()
{
    cOVState_onUpdate(this);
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
                cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextInfo))->setVisible(0);
            }
        }
        enableCancelButton(1);
        miStartPingTick = (unsigned int)0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_enableCancelButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_Text_CancelGame[];
extern char str_Menu_b[];
extern "C" void cUIMenu_setSelectedByIndex(void* menu, int index);

/**
 * Shows or hides the online-error overlay's "Cancel game" option.
 *
 * Sets the "Text_CancelGame" text visible and live (setVisible(@p on), setStatic(!@p on)). When showing it, also gives
 * the "Menu_b" menu the focus (setFocus(1)) and selects its entry 1 (cUIMenu_setSelectedByIndex). The online-error
 * overlay's cOVState_PAUSE_ONLINE_ERROR_onCreateScreen and cOVState_PAUSE_ONLINE_ERROR_onUpdate call it.
 *
 * @param on  true to show and select the option, false to hide it and make it static
 */
void cOVState_PAUSE_ONLINE_ERROR::enableCancelButton(bool on)
{
    cUIThing* cancelText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Text_CancelGame));
    cancelText->setVisible(on);
    cancelText->setStatic(!on);
    if (on) {
        cUIThing* menuWidget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Menu_b));
        menuWidget->setFocus(1);
        cUIMenu_setSelectedByIndex(menuWidget, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cOVState_PAUSE_ONLINE_ERROR_doContinueCancel(cOVState_PAUSE_ONLINE_ERROR* self, cUIThing* item,
                                                             int msg);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_setContinueHighLight(cOVState_PAUSE_ONLINE_ERROR* self, int on);
extern "C" void cOVState_PAUSE_ONLINE_ERROR_setCancelHighLight(cOVState_PAUSE_ONLINE_ERROR* self, int on);
extern char str_Text_CancelGame[];
extern char str_Text_ContinueGame[];

/**
 * Online pause error overlay: handles its Continue/Cancel widgets.
 *
 * Ignores a null widget. kONNEXT (select) runs cOVState_PAUSE_ONLINE_ERROR_doContinueCancel; kONGAINFOCUS (focus)
 * highlights the widget gaining focus (Text_CancelGame or Text_ContinueGame) and unhighlights the other with
 * cOVState_PAUSE_ONLINE_ERROR_setCancelHighLight/cOVState_PAUSE_ONLINE_ERROR_setContinueHighLight.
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
        if (id == GetHashValue32(str_Text_CancelGame)) {
            setCancelHighLight(1);
            setContinueHighLight(0);
        } else {
            int id2 = item->mHashName;
            if (id2 == GetHashValue32(str_Text_ContinueGame)) {
                setContinueHighLight(1);
                setCancelHighLight(0);
            }
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_displayPingTimedOut);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern char str_TextInfo[];
extern char str_kT_PauseErrorServerCheckTimedOut[];

/**
 * Reports that the server check timed out: TextInfo gets kT_PauseErrorServerCheckTimedOut.
 *
 * Called by the overlay update (cOVState_PAUSE_ONLINE_ERROR_onUpdate) when the ping runs out with no reply. The text is set only
 * while +0xA0 is set, and TextInfo's visibility is set to +0xA0 without a null check on the object.
 */
void cOVState_PAUSE_ONLINE_ERROR::displayPingTimedOut()
{
    if (mpScreen != 0) {
        cUIText* infoText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextInfo));
        if (infoText != 0 && mbShouldDisplayAuxInfo != 0) {
            infoText->setUnicodeStringByID(GetHashValue32(str_kT_PauseErrorServerCheckTimedOut));
        }
        infoText->setVisible(mbShouldDisplayAuxInfo);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_displayPingReceived);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern "C" void cOVState_PAUSE_ONLINE_ERROR_setContinueOptionVisible(cOVState_PAUSE_ONLINE_ERROR* self, int visible);
extern char str_TextInfo[];
extern char str_kT_PauseErrorOpponentDisconnected[];

/**
 * Reports that the server answered, so the opponent dropped: shows kT_PauseErrorOpponentDisconnected and the
 * continue option.
 *
 * Called by cOVState_PAUSE_ONLINE_ERROR_onUpdate when a reply came while the race runs, the local rider has not finished and this
 * machine is not flagged. The text is set only while +0xA0 is set; TextInfo's visibility becomes +0xA0 (no
 * null check), then setContinueOptionVisible(self, 1).
 */
void cOVState_PAUSE_ONLINE_ERROR::displayPingReceived()
{
    if (mpScreen != 0) {
        cUIText* infoText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextInfo));
        if (infoText != 0 && mbShouldDisplayAuxInfo != 0) {
            infoText->setUnicodeStringByID(GetHashValue32(str_kT_PauseErrorOpponentDisconnected));
        }
        infoText->setVisible(mbShouldDisplayAuxInfo);
        setContinueOptionVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_doContinueCancel);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void cGame_exit(void* game, int a);
extern "C" void cAI_finishRemotePlayer(void* p);
// cUIStateStack_pop returns its last list node in $v0; the unit declares it void.
void* cUIStateStack_pop_r(void* self, int a1) __asm__("cUIStateStack_pop");
extern int cPauseState_Flags;
extern int cPauseState_StackIdx;
extern int cPauseState_Stack[];
extern int cPauseState_FlagsTable[];

/**
 * Online pause error overlay: continues the race without the lost player, or quits it.
 *
 * Pops the overlay off the UI stack and sets this state's transition bits; widget id eOptionContinue (its mMiscData)
 * finishes the remote player with cAI_finishRemotePlayer and restores the previous pause flags from the pause stack,
 * any other widget exits the game with cGame_exit(0).
 *
 * @param item  the widget that was selected
 * @param msg   the event (not read)
 */
void cOVState_PAUSE_ONLINE_ERROR::doContinueCancel(cUIThing* item, int msg)
{
    cUIStateStack_pop_r(&mpEngine->mStateStack, 1);
    mAttrState = (mAttrState & ~0x3F00) | 0x780;
    switch (item->mMiscData) {
    case eOptionContinue:
        cAI_finishRemotePlayer(SSXApp->Game->AI);
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
        break;
    case eOptionCancel:
    default:
        cGame_exit(SSXApp->Game, 0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_setContinueOptionVisible);
#ifdef SKIP_ASM
extern char str_Text_ContinueGame[];
extern char str_kT_OVRContinueRacing[];
extern char str_Menu_b[];
extern "C" void cUIMenu_setSelectedByIndex(void* menu, int index);

/**
 * Shows or hides the "continue racing" choice of the online-error screen.
 *
 * Text_ContinueGame gets kT_OVRContinueRacing, is static while hidden (slot 8, setStatic), takes
 * visibility @p visible and choice 4, which cOVState_PAUSE_ONLINE_ERROR_doContinueCancel answers with cAI_finishRemotePlayer. When shown,
 * "Menu" selects row 0.
 *
 * @param visible  nonzero to show the option (On Tour bVisible)
 */
void cOVState_PAUSE_ONLINE_ERROR::setContinueOptionVisible(int visible)
{
    cUIThing* continueText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Text_ContinueGame));
    if (continueText != 0) {
        cUIText_setUnicodeStringByID((cUIText*)continueText, GetHashValue32(str_kT_OVRContinueRacing));
        continueText->setStatic(visible ^ 1);
        continueText->setVisible(visible);
        continueText->mMiscData = eOptionContinue;
    }
    continueText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Menu_b));
    if (continueText != 0 && visible) {
        cUIMenu_setSelectedByIndex(continueText, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_setContinueHighLight);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_Text_ContinueGame[];
extern char str_Continueps2X[];
extern char str_ContinueButtonBack[];

// A tARGB with EA's (A, R, G, B) constructor (ours has none).
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

// cUIThing_vtbl slot 11 (setColour). On Tour's takes the colour by reference (const tARGB&) and the call passes a
// temporary; the header's pointer form makes the caller build it first, so the call is by hand.
typedef sVEntry<void(void*, const tARGB&)> tSetColourSlot;

/**
 * Highlights or unhighlights the Continue option of the online pause error overlay.
 *
 * Colours Text_ContinueGame white when @p on, else (1, 0, 0, 0), and shows the Continueps2X button and
 * ContinueButtonBack only when highlighted.
 *
 * @param on  nonzero to highlight
 */
void cOVState_PAUSE_ONLINE_ERROR::setContinueHighLight(int on)
{
    cUIThing* continueText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Text_ContinueGame));
    cUIThing* buttonIcon = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Continueps2X));
    cUIThing* buttonBack = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ContinueButtonBack));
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
INCLUDE_ASM("fe/ovstatepause", cOVState_PAUSE_ONLINE_ERROR_setCancelHighLight);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_Text_CancelGame[];
extern char str_Cancelps2X[];
extern char str_CancelButtonBack[];

/**
 * Highlights or unhighlights the Cancel option of the online pause error overlay.
 *
 * Colours Text_CancelGame white when @p on, else (1, 0, 0, 0), and shows the Cancelps2X button and
 * CancelButtonBack only when highlighted.
 *
 * @param on  nonzero to highlight
 */
void cOVState_PAUSE_ONLINE_ERROR::setCancelHighLight(int on)
{
    cUIThing* cancelText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Text_CancelGame));
    cUIThing* buttonIcon = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Cancelps2X));
    cUIThing* buttonBack = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_CancelButtonBack));
    if (on) {
        cancelText->setColour(tARGBInit(1.0f, 1.0f, 1.0f, 1.0f));
    } else {
        cancelText->setColour(tARGBInit(1.0f, 0.0f, 0.0f, 0.0f));
    }
    buttonIcon->setVisible(on);
    buttonBack->setVisible(on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_HEAT_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
#include "ai/ai.h"
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cOVTemplate_Simple_onCreateScreen(void* self);
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int idx);
extern "C" char* cBENewPlayerInterface_getRiderName(void* iface, int idx);
extern "C" char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" char* cBECharacterInterface_getShortNameByCharacter(void* iface, int id, int a2);
extern "C" void* cBEScoreInterface_getCurrentHighScore(void* iface, int idx);
extern "C" char* formatMinutesSeconds(void* p);
extern "C" unsigned short* strcpy3_BD20(unsigned short* dst, char* src) __asm__("strcpy3");
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void sprintf2(unsigned short* buf, unsigned short* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
void cUIText_setAsciiString(cUIText* text, const char* s) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" void cUIState_hideObjSafe(void* self, char* name);
extern "C" void cUIState_showObjSafe(void* self, char* name);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_MenuSound(void*, int);
extern "C" void cSSXAudio_SpeakPAEventStart(void* self);
extern char str_OV_darkblue[];
extern char str_track_event[];
extern char str_kT_cmnRaceCaps_b[];
extern unsigned short str_pct_s_pct_s_k[];
extern char str_title_b[];
extern char str_kT_CMNStateMultiPlay[];
extern char str_kT_CMNStateQuickPlay[];
extern char str_riderpct_d[];

// FELocale's getStringByHash (slot 4) by hand: its vtable slot is read before the key is hashed, and a real virtual
// call keeps the slot's address (vtable + 0x20) live across GetHashValue32 where retail indexes the vtable twice.
static inline unsigned short* lookupString_1FB6B8(char* name)
{
    cFELocale* g = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVEntry<unsigned short*(void*, int)>* vt = (sVEntry<unsigned short*(void*, int)>*)VPTR_OF(cUILocaleInterface, g);
    void* t = vthis(g, vt[4]);
    return vt[4].fn(t, GetHashValue32(name));
#else
    return g->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

/**
 * Builds the race pre-event overlay: the event title, the heat's tab and objective, and the rider list.
 *
 * Adds the "40race_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each and runs
 * cOVTemplate_Simple_onCreateScreen. "track_event" gets "<location> - <race>" (kT_cmnRaceCaps_b). In career (game path
 * 0) the heat's tab is shown ("tab_qualifier" for iHeatNum 0 / 1, "tab_semifinal" 2, "tab_final" 3) and "title_b"
 * hidden; other paths hide the tabs and title it kT_CMNStateMultiPlay (online) or kT_CMNStateQuickPlay.
 * "objTextLine1" reads kT_CMNRaceTop3SemiFinal (heat 1), kT_OVRRaceObjectives20 (heat 2) or kT_OVRRaceObjectives15.
 * Rows "rider1".."rider6" get each allocated rider's short name (GameModeMan's iCharacters / iCheatCharacters),
 * online the human riders' as "<name> (<player name>)"; rows past the AI's rider count are hidden. "topTime" shows the
 * event's record time (cBEScoreInterface_getCurrentHighScore on BE interface 8). Plays menu sound
 * keMenuSoundType_IGOverlayPopup and the announcer's event-start line.
 */
void cOVState_HEAT_PREEVENT::onCreateScreen()
{
    char name[0x20];
    unsigned short title[0x38];
    unsigned short line[104];
    char riderName[0xD0];
    cUIEngine* eng = mpEngine;
    cUIScreen* scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("40race_pre"), 0);
    mpScreen = scr;
    if (scr != 0)
        scr->playFrame(0, 0);
    eng = mpEngine;
    scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32(str_OV_darkblue), 0);
    if (scr != 0)
        scr->playFrame(0, 0);
    cOVTemplate_Simple_onCreateScreen(this);
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    void* iface2 = cBE::getBE()->getInterface(2);
    void* iface0 = cBE::getBE()->getInterface(0);
    void* iface8 = cBE::getBE()->getInterface(8);
    cGameModeMan* stats = SSXApp->GameModeMan;
    int heat = stats->iHeatNum;
    int human0 = players->getHumanRider(0);
    int human1 = players->getHumanRider(1);
    cUIThing* textObj = mpScreen->getObjectByHashName(GetHashValue32(str_track_event));
    strcpy3_BD20(title, cBENewRaceInterface_getLocationName1(iface0));
    unsigned short* race = lookupString_1FB6B8(str_kT_cmnRaceCaps_b);
    sprintf2(line, str_pct_s_pct_s_k, title, race);
    cUIText_setUnicodeString(textObj, line);
    hideObjSafe("tab_qualifier");
    hideObjSafe("tab_semifinal");
    hideObjSafe("tab_final");
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        switch (heat) {
        case 0:
        case cGameModeMan::kHeat1:
            showObjSafe("tab_qualifier");
            break;
        case cGameModeMan::kHeat2:
            showObjSafe("tab_semifinal");
            break;
        case cGameModeMan::kFinalHeat:
            showObjSafe("tab_final");
            break;
        }
        hideObjSafe(str_title_b);
    } else {
        textObj = mpScreen->getObjectByHashName(GetHashValue32(str_title_b));
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
            cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_CMNStateMultiPlay));
        else
            cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_CMNStateQuickPlay));
    }
    textObj = mpScreen->getObjectByHashName(GetHashValue32("objTextLine1"));
    if (heat == cGameModeMan::kHeat1)
        cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32("kT_CMNRaceTop3SemiFinal"));
    else if (heat == cGameModeMan::kHeat2)
        cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32("kT_OVRRaceObjectives20"));
    else
        cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32("kT_OVRRaceObjectives15"));
    int numRiders = SSXApp->Game->AI->NumberOfRidersAllocated;
    for (int i = 0; i < 6; i++) {
        int character = stats->iCharacters[i];
        int cheat = stats->iCheatCharacters[i];
        sprintf(name, str_riderpct_d, i + 1);
        textObj = mpScreen->getObjectByHashName(GetHashValue32(name));
        if (i < numRiders) {
            if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER && i == human0) {
                char* shortName = cBECharacterInterface_getShortNameByCharacter(iface2, character, cheat);
                sprintf(riderName, "%s (%s)", shortName, players->getRiderName(human0));
                cUIText_setAsciiString((cUIText*)textObj, riderName);
            } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER && i == human1) {
                char* shortName = cBECharacterInterface_getShortNameByCharacter(iface2, character, cheat);
                sprintf(riderName, "%s (%s)", shortName, players->getRiderName(human1));
                cUIText_setAsciiString((cUIText*)textObj, riderName);
            } else {
                cUIText_setAsciiString((cUIText*)textObj,
                                       cBECharacterInterface_getShortNameByCharacter(iface2, character, cheat));
            }
        } else {
            textObj->setVisible(0);
        }
    }
    textObj = mpScreen->getObjectByHashName(GetHashValue32("topTime"));
    cUIText_setAsciiString((cUIText*)textObj, formatMinutesSeconds(cBEScoreInterface_getCurrentHighScore(iface8, 0)));
    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), keMenuSoundType_IGOverlayPopup);
    cSSXAudio_SpeakPAEventStart(cAudioInterface_bxAudio());
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_HEAT_PREEVENT_onGainFocus);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int idx);
extern "C" void cOVState_triggerTextFade(void* self, char* text, char* label);
extern "C" void cUIState_onGainFocus(void* self);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_riderpct_d[];
extern char str_at_TextPulseWhiteOrange[];

/**
 * Gains focus on the race pre-event overlay: pulses the riders' labels and starts the online overlay timeout.
 *
 * Runs cUIState_onGainFocus, then plays "@TextPulseWhiteOrange" (cOVState_triggerTextFade) on "rider<n>" for the first
 * human rider (cBENewPlayerInterface_getHumanRider(.., 0) + 1) and, in an online race (cBENewRaceInterface_newRace's
 * cGamePath == kGAMEPATH_MULTIPLAYER), for the second. With a cGameComm_mGameComm link it sets mOverlayTimeout to 1200
 * frames, after which cOVState_HEAT_PREEVENT_onUpdate closes the overlay. The overlay factory builds this state (vtable
 * cOVState_HEAT_PREEVENT_vtbl, screen "40race_pre") for overlay type 8. BE interface 0 is fetched and unused.
 */
void cOVState_HEAT_PREEVENT::onGainFocus(cUIState*)
{
    char buf[32];
    cUIState_onGainFocus(this);
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    sprintf(buf, str_riderpct_d, cBENewPlayerInterface_getHumanRider(iface, 0) + 1);
    cOVState_triggerTextFade(this, buf, str_at_TextPulseWhiteOrange);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        sprintf(buf, str_riderpct_d, cBENewPlayerInterface_getHumanRider(iface, 1) + 1);
        cOVState_triggerTextFade(this, buf, str_at_TextPulseWhiteOrange);
    }
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = 1200;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_HEAT_PREEVENT_onLoseFocus);
#ifdef SKIP_ASM

/**
 * Loses focus on the race pre-event overlay: stops the online overlay timeout.
 *
 * Sets cGameComm_mGameComm's mOverlayTimeout to -1 when there is a link.
 */
void cOVState_HEAT_PREEVENT::onLoseFocus(cUIState*)
{
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_HEAT_PREEVENT_onUpdate);
#ifdef SKIP_ASM
extern int cOVStateManager_mStatus;
extern "C" void* cOVState_onUpdate(void* self);

/**
 * Updates the race pre-event overlay and closes it when the online overlay timeout runs out.
 *
 * Runs cOVState_onUpdate; when cGameComm_mGameComm exists and its mOverlayTimeout has counted down to 0, sets it to -1
 * and cOVStateManager_mStatus to 1 (go to the next overlay).
 */
void cOVState_HEAT_PREEVENT::onUpdate()
{
    cOVState_onUpdate(this);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && gameComm->mOverlayTimeout == 0) {
        gameComm->mOverlayTimeout = -1;
        cOVStateManager_mStatus = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_FREESTYLE_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

struct sColour {
    float r, g, b, a;
    sColour(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
};

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

extern "C" void* cBE_getBE();

// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");

extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);



extern "C" void* cUIScreen_playFrame_BD20(void* screen, int a1, int a2) __asm__("cUIScreen_playFrame");

void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");

extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);

extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int idx);

extern "C" int sprintf(char* buf, const char* fmt, ...);

void cUIText_setAsciiString(cUIText* text, const char* s) __asm__("cUIText_setAsciiString__FP7cUITextPCc");

extern "C" void cUIState_hideObjSafe(void* self, char* name);

extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);

extern char str_OV_darkblue[];

extern char str_pct_d_j[];

extern "C" void cOVTemplate_Simple_onCreateScreen(void* self);
extern "C" char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" unsigned short* strcpy3_BD20(unsigned short* dst, char* src) __asm__("strcpy3");
extern "C" void sprintf2(unsigned short* buf, unsigned short* fmt, ...);
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
extern "C" int cGameModeMan_getHeatScore(void* stats, int id, int kind);
extern "C" char* cBECharacterInterface_getShortNameByCharacter(void* iface, int id, int a2);
extern "C" void cUIState_showObjSafe(void* self, char* name);
signed char cBENewPlayerInterface_getRiderCharID(void* self, int riderIndex)
    __asm__("cBENewPlayerInterface_getRiderCharID__FPvi");
extern "C" signed char cBENewPlayerInterface_getRiderCheatCharID(void* self, int index);
extern "C" void* cBEScoreInterface_getCurrentHighScore(void* iface, int idx);
extern int cGameModeMan_iCharRank[];
// The "%d" format str_pct_d_j, reached gp-relative here: a sized declaration of the same string.
extern char str_pct_d_j_n[3] __asm__("str_pct_d_j");
extern unsigned short str_pct_s_pct_s_k[];
extern char str_41freestyle_pre[];
extern char str_track_event[];
extern char str_kT_cmnSlopeCaps[];
extern char str_kT_cmnBigAirCaps[];
extern char str_kT_cmnPipeCaps[];
extern char str_objText1[];
extern char str_objText2[];
extern char str_kT_FSOBJ2HeatsQF[];
extern char str_kT_FSOBJHeatsGrandTtl[];
extern char str_kT_FSOBJEarnXpts[];
extern char str_kT_CMNHELPEarnedEnoughPoints[];
extern char str_bullet1[];
extern char str_kT_FSOBJFinalSolo[];
extern char str_kT_OVRCMNPlaceTop3Medal[];
extern char str_kT_OVRCMNCollPointAndMulti[];
extern char str_kT_OVRCMNCollPointIcons[];
extern char str_heat1_tab[];
extern char str_heat2_tab[];
extern char str_finalheat_tab[];
extern char str_title_b[];
extern char str_kT_CMNStateMultiPlay[];
extern char str_kT_CMNStateQuickPlay[];
extern char str_heat1[];
extern char str_kT_OVRCMNHeat1[];
extern char str_kT_OVRCMNScoreColon[];
extern char str_column_secondrun[];
extern char str_column_total[];
extern char str_rider_pct_d[];
extern char str_run_1_pct_d[];
extern char str_run_2_pct_d[];
extern char str_total_pct_d[];
extern char str_dash_sp_dash_sp_dash[];
extern char str_p0rider[];
extern char str_p0run1[];
extern char str_p1rider[];
extern char str_p1dashes[];
extern char str_topScore[];


static inline unsigned short* lookupString_1FBD20(char* name)
{
    cFELocale* g = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVEntry<unsigned short*(void*, int)>* vt = (sVEntry<unsigned short*(void*, int)>*)VPTR_OF(cUILocaleInterface, g);
    void* t = vthis(g, vt[4]);
    return vt[4].fn(t, GetHashValue32(name));
#else
    return g->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

static inline void* getObj_1FBD20(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Builds the freestyle pre-event overlay: the event title, the heat's objectives and tab, and the standings table.
 *
 * Adds the "41freestyle_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each and runs
 * cOVTemplate_Simple_onCreateScreen (cOVState_onCreateScreen plus the "overlayMenu" option). Reads cBENewRaceInterface_newRace's cGameMode
 * and cGamePath and SSXApp->GameModeMan's iHeatNum.
 *
 * "track_event" gets "<location> - <event>" ("%s - %s" through sprintf2; the location name from cBENewRaceInterface_getLocationName1, the
 * event kT_cmnSlopeCaps / kT_cmnBigAirCaps / kT_cmnPipeCaps for cGameMode 1 / 2 / 3). On game path 0 (career) the
 * objectives depend on the heat: heat 1 shows kT_FSOBJ2HeatsQF and kT_FSOBJHeatsGrandTtl; heat 2 shows how many points
 * the player still needs (kT_FSOBJEarnXpts with the third-placed rider's two-heat total minus the player's heat-1
 * score, or kT_CMNHELPEarnedEnoughPoints) and hides "objText2" and "bullet1"; otherwise kT_FSOBJFinalSolo and
 * kT_OVRCMNPlaceTop3Medal. Other paths show kT_OVRCMNPlaceTop3Medal and, offline, kT_OVRCMNCollPointAndMulti
 * (slopestyle) or kT_OVRCMNCollPointIcons; online "objText2" is hidden. Career shows the tab of the current heat
 * ("heat1_tab", "heat2_tab", "finalheat_tab") and hides "title_b"; other paths hide the tabs and title it
 * kT_CMNStateMultiPlay (online) or kT_CMNStateQuickPlay.
 *
 * The table: column "heat1" reads kT_OVRCMNHeat1, or kT_OVRCMNScoreColon in the final heat and outside career, where
 * "column_secondrun" and "column_total" are hidden too (also in heat 1). Rows "rider1".."rider3" list the first three
 * riders of the standings order cGameModeMan_iCharRank other than the human player: name (cBECharacterInterface_getShortNameByCharacter with GameModeMan's
 * iCharacters / iCheatCharacters), heat score (cGameModeMan_getHeatScore heat 0, or 2 in the final), and in career heat
 * 2 the second-run and total scores; "- - -" otherwise. "p0rider" gets the player's name and "p0run1" the player's
 * heat-1 score in career heat 2 ("- - -" otherwise); "p1rider" gets the second player online, else it and "p1dashes"
 * are hidden. "topScore" shows the event's record (cBEScoreInterface_getCurrentHighScore on BE interface 8) with "%d".
 */
void cOVState_FREESTYLE_PREEVENT::onCreateScreen()
{
    unsigned short title[0x38];
    unsigned short line[104];
    cOVState* overlay = (cOVState*)this;
    void* eng = overlay->mpEngine;
    void* scr = cUIEngine_addScreenByHashName(eng, this, GetHashValue32(str_41freestyle_pre), 0);
    overlay->mpScreen = (cUIScreen*)scr;
    if (scr != 0)
        cUIScreen_playFrame_BD20(scr, 0, 0);
    eng = (void*)overlay->mpEngine;
    scr = cUIEngine_addScreenByHashName(eng, this, GetHashValue32(str_OV_darkblue), 0);
    if (scr != 0)
        cUIScreen_playFrame_BD20(scr, 0, 0);
    cOVTemplate_Simple_onCreateScreen(this);
    void* iface0 = cBE_getInterface_Fv(cBE_getBE(), 0);
    void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
    void* iface2 = cBE_getInterface_Fv(cBE_getBE(), 2);
    void* iface8 = cBE_getInterface_Fv(cBE_getBE(), 8);
    cGameModeMan* stats = SSXApp->GameModeMan;
    int mode = stats->iHeatNum;
    void* textObj = getObj_1FBD20(overlay, str_track_event);
    strcpy3_BD20(title, cBENewRaceInterface_getLocationName1(iface0));
    unsigned short* str = 0;
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_SLOPESTYLE:
        str = lookupString_1FBD20(str_kT_cmnSlopeCaps);
        break;
    case kGAMEMODE_BIGAIR:
        str = lookupString_1FBD20(str_kT_cmnBigAirCaps);
        break;
    case kGAMEMODE_HALFPIPE:
        str = lookupString_1FBD20(str_kT_cmnPipeCaps);
        break;
    }
    sprintf2(line, str_pct_s_pct_s_k, title, str);
    cUIText_setUnicodeString(textObj, line);
    void* text = getObj_1FBD20(overlay, str_objText1);
    cUIThing* sub = (cUIThing*)getObj_1FBD20(overlay, str_objText2);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        if (mode == cGameModeMan::kHeat1) {
            cUIText_setUnicodeStringByID((cUIText*)text, GetHashValue32(str_kT_FSOBJ2HeatsQF));
            cUIText_setUnicodeStringByID((cUIText*)sub, GetHashValue32(str_kT_FSOBJHeatsGrandTtl));
        } else if (mode == cGameModeMan::kHeat2) {
            int total = cGameModeMan_getHeatScore(stats, cGameModeMan_iCharRank[2], 0) + cGameModeMan_getHeatScore(stats, cGameModeMan_iCharRank[2], 1);
            int n = total - cGameModeMan_getHeatScore(stats, cBENewPlayerInterface_getHumanRider(iface1, 0), 0);
            if (n > 0) {
                unsigned short buf[800];
                unsigned short* fmt = lookupString_1FBD20(str_kT_FSOBJEarnXpts);
                sprintf1(buf, fmt, n);
                cUIText_setUnicodeString(text, buf);
            } else {
                cUIText_setUnicodeStringByID((cUIText*)text, GetHashValue32(str_kT_CMNHELPEarnedEnoughPoints));
            }
            sub->setVisible(0);
            cUIState_hideObjSafe(this, str_bullet1);
        } else {
            cUIText_setUnicodeStringByID((cUIText*)text, GetHashValue32(str_kT_FSOBJFinalSolo));
            cUIText_setUnicodeStringByID((cUIText*)sub, GetHashValue32(str_kT_OVRCMNPlaceTop3Medal));
        }
    } else {
        cUIText_setUnicodeStringByID((cUIText*)text, GetHashValue32(str_kT_OVRCMNPlaceTop3Medal));
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
            sub->setVisible(0);
        else if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE)
            cUIText_setUnicodeStringByID((cUIText*)sub, GetHashValue32(str_kT_OVRCMNCollPointAndMulti));
        else
            cUIText_setUnicodeStringByID((cUIText*)sub, GetHashValue32(str_kT_OVRCMNCollPointIcons));
    }
    cUIState_hideObjSafe(this, str_heat1_tab);
    cUIState_hideObjSafe(this, str_heat2_tab);
    cUIState_hideObjSafe(this, str_finalheat_tab);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        switch (mode) {
        case 0:
        case cGameModeMan::kHeat1:
            cUIState_showObjSafe(this, str_heat1_tab);
            break;
        case cGameModeMan::kHeat2:
            cUIState_showObjSafe(this, str_heat2_tab);
            break;
        case cGameModeMan::kFinalHeat:
            cUIState_showObjSafe(this, str_finalheat_tab);
            break;
        }
        cUIState_hideObjSafe(this, str_title_b);
    } else {
        textObj = getObj_1FBD20(overlay, str_title_b);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
            cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_CMNStateMultiPlay));
        else
            cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_CMNStateQuickPlay));
    }
    textObj = getObj_1FBD20(overlay, str_heat1);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        if (mode >= 3)
            cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_OVRCMNScoreColon));
        else
            cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_OVRCMNHeat1));
        if (mode == cGameModeMan::kHeat1 || mode == cGameModeMan::kFinalHeat) {
            cUIState_hideObjSafe(this, str_column_secondrun);
            cUIState_hideObjSafe(this, str_column_total);
        }
    } else {
        cUIText_setUnicodeStringByID((cUIText*)textObj, GetHashValue32(str_kT_OVRCMNScoreColon));
        cUIState_hideObjSafe(this, str_column_secondrun);
        cUIState_hideObjSafe(this, str_column_total);
    }
    {
        int k = 0;
        for (int i = 1; i < 4; i++, k++) {
            char name[0x20];
            char num[0x10];
            int id = cGameModeMan_iCharRank[k];
            if (id == cBENewPlayerInterface_getHumanRider(iface1, 0)) {
                k++;
                id = cGameModeMan_iCharRank[k];
            }
            sprintf(name, str_rider_pct_d, i);
            void* cell = getObj_1FBD20(overlay, name);
            if (cell != 0)
                cUIText_setAsciiString((cUIText*)cell, cBECharacterInterface_getShortNameByCharacter(iface2, stats->iCharacters[id], stats->iCheatCharacters[id]));
            sprintf(name, str_run_1_pct_d, i);
            cell = getObj_1FBD20(overlay, name);
            if (cell != 0) {
                sprintf(num, str_pct_d_j,
                        cGameModeMan_getHeatScore(stats, id, mode == cGameModeMan::kFinalHeat ? 2 : 0));
                cUIText_setAsciiString((cUIText*)cell, num);
            }
            sprintf(name, str_run_2_pct_d, i);
            cell = getObj_1FBD20(overlay, name);
            if (cBENewRaceInterface_newRace.cGamePath == 0 && mode == cGameModeMan::kHeat2) {
                char name2[0x20];
                char total[0x10];
                sprintf(num, str_pct_d_j_n, cGameModeMan_getHeatScore(stats, id, 1));
                cUIText_setAsciiString((cUIText*)cell, num);
                sprintf(name2, str_total_pct_d, i);
                cell = getObj_1FBD20(overlay, name2);
                int run1Score = cGameModeMan_getHeatScore(stats, id, 0);
                int run2Score = cGameModeMan_getHeatScore(stats, id, 1);
                sprintf(total, str_pct_d_j_n, run1Score + run2Score);
                cUIText_setAsciiString((cUIText*)cell, total);
            } else {
                cUIText_setAsciiString((cUIText*)cell, str_dash_sp_dash_sp_dash);
            }
        }
    }
    int idx = cBENewPlayerInterface_getHumanRider(iface1, 0);
    textObj = getObj_1FBD20(overlay, str_p0rider);
    cUIText_setAsciiString((cUIText*)textObj, cBECharacterInterface_getShortNameByCharacter(iface2, cBENewPlayerInterface_getRiderCharID(iface1, idx), cBENewPlayerInterface_getRiderCheatCharID(iface1, idx)));
    textObj = getObj_1FBD20(overlay, str_p0run1);
    if (cBENewRaceInterface_newRace.cGamePath == 0 && mode == cGameModeMan::kHeat2) {
        char buf[0x10];
        int score = cGameModeMan_getHeatScore(stats, cBENewPlayerInterface_getHumanRider(iface1, 0), 0);
        sprintf(buf, str_pct_d_j, score);
        cUIText_setAsciiString((cUIText*)textObj, buf);
    } else {
        cUIText_setAsciiString((cUIText*)textObj, str_dash_sp_dash_sp_dash);
    }
    textObj = getObj_1FBD20(overlay, str_p1rider);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        idx = cBENewPlayerInterface_getHumanRider(iface1, 1);
        cUIText_setAsciiString((cUIText*)textObj, cBECharacterInterface_getShortNameByCharacter(iface2, cBENewPlayerInterface_getRiderCharID(iface1, idx), cBENewPlayerInterface_getRiderCheatCharID(iface1, idx)));
    } else {
        ((cUIThing*)textObj)->setVisible(0);
        cUIState_hideObjSafe(this, str_p1dashes);
    }
    textObj = getObj_1FBD20(overlay, str_topScore);
    {
        char buf[0x10];
        void* recordScore = cBEScoreInterface_getCurrentHighScore(iface8, 0);
        sprintf(buf, str_pct_d_j, recordScore);
        cUIText_setAsciiString((cUIText*)textObj, buf);
    }
    PC_HOOK(freestyle_preevent, this); // PC: a solo Freestyle's goal and clock (pc/tracks/freestyle.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_FREESTYLE_PREEVENT_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cUIState_onGainFocus(void* self);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cOVState_triggerTextFade(void* self, char* text, char* label);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_MenuSound(void*, int);
extern "C" void cSSXAudio_SpeakPAEventStart(void* self);
extern char str_at_TextPulseWhiteOrange[];
extern char str_p0rider[];
extern char str_p0run1[];
extern char str_p1rider[];
extern char str_p0dashes[];
extern char str_p1dashes[];

/**
 * Gains focus on the freestyle pre-event overlay: pulses the players' rows and plays its menu sound.
 *
 * Runs cUIState_onGainFocus and plays "@TextPulseWhiteOrange" (cOVState_triggerTextFade) on "p0rider" and on "p0dashes"
 * in heat 2 (SSXApp->GameModeMan's iHeatNum, kHeat2) or "p0run1" otherwise; in an online race
 * (cBENewRaceInterface_newRace's cGamePath == kGAMEPATH_MULTIPLAYER) also on "p1rider" and "p1dashes". Then plays menu
 * sound 0xE (cSSXAudio_MenuSound) and calls cSSXAudio_SpeakPAEventStart on the sound system (cAudioInterface_bxAudio()). BE interface
 * 0 is fetched and unused.
 */
void cOVState_FREESTYLE_PREEVENT::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    int* mode = (int*)SSXApp->GameModeMan;
    cOVState_triggerTextFade(this, str_p0rider, str_at_TextPulseWhiteOrange);
    if (*mode == cGameModeMan::kHeat2) {
        cOVState_triggerTextFade(this, str_p0dashes, str_at_TextPulseWhiteOrange);
    } else {
        cOVState_triggerTextFade(this, str_p0run1, str_at_TextPulseWhiteOrange);
    }
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        cOVState_triggerTextFade(this, str_p1rider, str_at_TextPulseWhiteOrange);
        cOVState_triggerTextFade(this, str_p1dashes, str_at_TextPulseWhiteOrange);
    }
    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), 0xE);
    cSSXAudio_SpeakPAEventStart(cAudioInterface_bxAudio());
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_MULTI_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
// self is a pause-menu UI state (no header yet): +0x10 its UI engine, +0x40 its screen.
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
void cUIText_setAsciiString(cUIText* text, const char* s) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cUIState_showObjSafe(void* self, char* name);
extern "C" void cUIState_hideObjSafe(void* self, char* name);
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int idx);
extern "C" char* cBENewPlayerInterface_getRiderName(void* iface, int idx);
extern "C" char* cBECharacterInterface_getShortName(void* iface, int id);
extern "C" void* cBEScoreInterface_getCurrentHighScore(void* iface, int idx);
extern "C" char* formatMinutesSeconds(void* p);
extern "C" void strcpy3(unsigned short* dst, char* src);
extern "C" void sprintf2(unsigned short* buf, unsigned short* fmt, ...);
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_50multifs_pre[];
extern char str_OV_darkblue[];
extern char str_title1[];
extern char str_kT_CMNStateMultiPlay[];
extern char str_title2[];
extern char str_kT_cmnSlopeCaps[];
extern char str_kT_cmnBigAirCaps[];
extern char str_kT_cmnPipeCaps[];
extern char str_kT_cmnRaceCaps_b[];
extern unsigned short str_pct_s_Jam_b[];
extern unsigned short str_pct_s_pct_s_k[];
extern char str_name[];
extern char str_obj1[];
extern char str_obj2[];
extern char str_bullet2[];
extern char str_kT_OVRCMNCollPointAndMulti[];
extern char str_kT_OVRCMNCollPointIcons[];
extern char str_kT_OVRCMNVs[];
extern char str_vs[];
extern char str_screendata1[];
extern char str_screendata[];
extern char str_kT_HELPFirstToBottom[];
extern char str_kT_OVRCMNBeatOppMaxTrick[];
extern char str_topScoreLabel[];
extern char str_kT_OVRCMNRecordTime[];
extern char str_kT_OVRCMNRecordScore[];
extern char str_topScore[];
extern char str_pct_d_j[];

struct sVE_1FC878 { short delta; short index; unsigned short* (*fn)(void*, int); };

static inline unsigned short* lookupString_1FC878(char* name)
{
    cFELocale* g = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVE_1FC878* vt = (sVE_1FC878*)VPTR_OF(cUILocaleInterface, g);
    void* t = vthis(g, vt[4]);
    return vt[4].fn(t, GetHashValue32(name));
#else
    return g->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

static inline int getField_1FC878(signed char* g, int off)
{
    return g[off];
}

static inline bool isField_1FC878(signed char* g, int off, int v)
{
    return g[off] == v;
}

static inline void* getObj_1FC878(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Builds the two-player pre-event overlay: titles, both players' names, the objectives and the event record.
 *
 * Adds the "50multifs_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each and runs
 * cOVState_onCreateScreen. Reads cBENewRaceInterface_newRace's cGameMode, cGamePath and cGameEvent.
 *
 * "title1" reads kT_CMNStateMultiPlay (set twice). "title2" gets "<location> - <event>" ("%s - %s" through sprintf2;
 * the location from cBENewRaceInterface_getLocationName1, the event kT_cmnRaceCaps_b / kT_cmnSlopeCaps / kT_cmnBigAirCaps / kT_cmnPipeCaps for
 * cGameMode 5 / 1 / 2 / 3, kGAMEMODE_TIMECHALLENGE / _SLOPESTYLE / _BIGAIR / _HALFPIPE), or "<location> - Jam" for
 * cGameMode 6 (kGAMEMODE_PNTSCHALLENGE). Quirk: the "%s - %s" call passes only the location;
 * the event string reaches it because the compiler keeps it in $a3 (fine on the PS2, garbage elsewhere: the host's
 * hook quirk_preevent_title passes it, docs/port/QUIRKS.md). "name" gets
 * player 1 (the online player name cBENewPlayerInterface_getRiderName on game path 2, else cBECharacterInterface_getShortName of the first
 * human rider); "vs" gets kT_OVRCMNVs formatted with player 2's name, found the same way.
 *
 * For cGameMode 1-3 "obj2" and "bullet2" are shown with kT_OVRCMNCollPointAndMulti (slopestyle) or
 * kT_OVRCMNCollPointIcons, otherwise hidden; modes 2-3 hide "screendata1", modes 5-6 hide "screendata" and
 * "screendata1". "obj1" reads kT_HELPFirstToBottom for cGameEvent 4, else kT_OVRCMNBeatOppMaxTrick. For cGameEvent 4 or
 * 0 "topScoreLabel" reads kT_OVRCMNRecordTime and "topScore" the record as a time (formatMinutesSeconds); otherwise
 * kT_OVRCMNRecordScore and the record with "%d". The record is cBEScoreInterface_getCurrentHighScore on BE interface 8.
 */
void cOVState_MULTI_PREEVENT::onCreateScreen()
{
    unsigned short title[0x38];
    unsigned short line[104];
    char rider[0x20];
    unsigned short label[304];
    char num[0x20];
    cOVState* overlay = (cOVState*)this;
    void* eng = overlay->mpEngine;
    void* scr = cUIEngine_addScreenByHashName(eng, this, GetHashValue32(str_50multifs_pre), 0);
    overlay->mpScreen = (cUIScreen*)scr;
    if (scr != 0)
        cUIScreen_playFrame(scr, 0, 0);
    eng = (void*)overlay->mpEngine;
    scr = cUIEngine_addScreenByHashName(eng, this, GetHashValue32(str_OV_darkblue), 0);
    if (scr != 0)
        cUIScreen_playFrame(scr, 0, 0);
    cOVState_onCreateScreen(this);
    signed char* gs = (signed char*)&cBENewRaceInterface_newRace;
    void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
    void* iface0 = cBE_getInterface_Fv(cBE_getBE(), 0);
    void* iface2 = cBE_getInterface_Fv(cBE_getBE(), 2);
    void* iface8 = cBE_getInterface_Fv(cBE_getBE(), 8);
    int mode4A = getField_1FC878(gs, 74);
    int mode48 = getField_1FC878(gs, 72);
    void* widget = getObj_1FC878(overlay, str_title1);
    cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_CMNStateMultiPlay));
    widget = getObj_1FC878(overlay, str_title2);
    strcpy3(title, cBENewRaceInterface_getLocationName1(iface0));
    unsigned short* str = 0;
    switch (getField_1FC878(gs, 72))
    {
    case kGAMEMODE_TIMECHALLENGE:
        str = lookupString_1FC878(str_kT_cmnRaceCaps_b);
        break;
    case kGAMEMODE_SLOPESTYLE:
        str = lookupString_1FC878(str_kT_cmnSlopeCaps);
        break;
    case kGAMEMODE_BIGAIR:
        str = lookupString_1FC878(str_kT_cmnBigAirCaps);
        break;
    case kGAMEMODE_HALFPIPE:
        str = lookupString_1FC878(str_kT_cmnPipeCaps);
        break;
    }
    unsigned short* lineFmt = str_pct_s_pct_s_k;
    if (mode48 == kGAMEMODE_PNTSCHALLENGE)
        sprintf2(line, str_pct_s_Jam_b, title, str);
    else if (!PC_HOOK_HANDLED(quirk_preevent_title, line, lineFmt, title, str))
        sprintf2(line, lineFmt, title);
    cUIText_setUnicodeString(widget, line);
    widget = getObj_1FC878(overlay, str_name);
    if (getField_1FC878((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_MULTIPLAYER)
        cUIText_setAsciiString((cUIText*)widget, cBENewPlayerInterface_getRiderName(iface1, 0));
    else
        cUIText_setAsciiString((cUIText*)widget, cBECharacterInterface_getShortName(iface2, cBENewPlayerInterface_getHumanRider(iface1, 0)));
    cUIText* status = (cUIText*)getObj_1FC878(overlay, str_obj1);
    if (mode48 >= 1 && mode48 <= 3)
    {
        cUIState_showObjSafe(this, str_obj2);
        cUIState_showObjSafe(this, str_bullet2);
        widget = getObj_1FC878(overlay, str_obj2);
        if (mode48 == kGAMEMODE_SLOPESTYLE)
            cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_OVRCMNCollPointAndMulti));
        else
            cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_OVRCMNCollPointIcons));
    }
    else
    {
        cUIState_hideObjSafe(this, str_obj2);
        cUIState_hideObjSafe(this, str_bullet2);
    }
    widget = getObj_1FC878(overlay, str_title1);
    cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_CMNStateMultiPlay));
    if (getField_1FC878((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_MULTIPLAYER)
        strcpy(rider, cBENewPlayerInterface_getRiderName(iface1, 1));
    else
        strcpy(rider, cBECharacterInterface_getShortName(iface2, cBENewPlayerInterface_getHumanRider(iface1, 1)));
    unsigned short* fmt = lookupString_1FC878(str_kT_OVRCMNVs);
    sprintf1(label, fmt, rider);
    cUIText_setUnicodeString(getObj_1FC878(overlay, str_vs), label);
    if (mode48 >= 2 && mode48 <= 3)
    {
        cUIState_hideObjSafe(this, str_screendata1);
    }
    else if (mode48 >= 5 && mode48 <= 6)
    {
        cUIState_hideObjSafe(this, str_screendata);
        cUIState_hideObjSafe(this, str_screendata1);
    }
    if (mode4A == kGAMEEVENT_RIVALTIME)
        status->setUnicodeStringByID(GetHashValue32(str_kT_HELPFirstToBottom));
    else
        status->setUnicodeStringByID(GetHashValue32(str_kT_OVRCMNBeatOppMaxTrick));
    widget = getObj_1FC878(overlay, str_topScoreLabel);
    if (mode4A == kGAMEEVENT_RIVALTIME || mode4A == kGAMEEVENT_RACE)
    {
        cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_OVRCMNRecordTime));
        void* record = cBEScoreInterface_getCurrentHighScore(iface8, 0);
        widget = getObj_1FC878(overlay, str_topScore);
        cUIText_setAsciiString((cUIText*)widget, formatMinutesSeconds(record));
    }
    else
    {
        cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_OVRCMNRecordScore));
        void* record = cBEScoreInterface_getCurrentHighScore(iface8, 0);
        widget = getObj_1FC878(overlay, str_topScore);
        sprintf(num, str_pct_d_j, record);
        cUIText_setAsciiString((cUIText*)widget, num);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_MULTI_PREEVENT_onGainTransition);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_screendata[];
extern char str_vsGroup[];
extern char str_objectives[];
extern char str_topScoreGroup[];

// mPosition is copied through this constructed vector: a plain t3Vector temporary grows the frame against retail.
struct sVec3_1FCEC0
{
    float x, y, z;
    sVec3_1FCEC0() {}
    sVec3_1FCEC0(float a, float b, float c) : x(a), y(b), z(c) {}
};

/**
 * Shifts the two-player pre-event overlay's groups for the event kind when its transition starts.
 *
 * Only when @p msg is nonzero. For cGameMode (cBENewRaceInterface_newRace, newRace.cGameMode) kGAMEMODE_BIGAIR or
 * kGAMEMODE_HALFPIPE it moves "screendata" 130 units right; for kGAMEMODE_TIMECHALLENGE or kGAMEMODE_PNTSCHALLENGE it
 * moves "vsGroup" by +40 and "objectives" by +67 on y and "topScoreGroup" by -48 on y (the
 * object's mPosition). BE interface 0 is fetched and unused.
 *
 * @param msg  nonzero on the transition the layout is applied for (the first-time flag)
 * @return always false
 */
bool cOVState_MULTI_PREEVENT::onGainTransition(int msg)
{
    if (msg != 0)
    {
    cBE_getInterface_Fv(cBE_getBE(), 0);
    int mode = cBENewRaceInterface_newRace.cGameMode;
    if (mode == kGAMEMODE_BIGAIR || mode == kGAMEMODE_HALFPIPE)
    {
        cUIThing* group = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_screendata));
        sVec3_1FCEC0 position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x + 130.0f, position.y, position.z);
    }
    else if (mode == kGAMEMODE_TIMECHALLENGE || mode == kGAMEMODE_PNTSCHALLENGE)
    {
        cUIThing* group = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_vsGroup));
        sVec3_1FCEC0 position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x, position.y + 40.0f, position.z);
        group = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_objectives));
        position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x, position.y + 67.0f, position.z);
        group = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_topScoreGroup));
        position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x, position.y - 48.0f, position.z);
    }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_MULTI_PREEVENT_onGainFocus);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_MenuSound(void*, int);
extern "C" void cUIState_onGainFocus(void* self);

/**
 * Gains focus on the two-player pre-event overlay: starts the online overlay timeout and plays its menu sound.
 *
 * Runs cUIState_onGainFocus, sets cGameComm_mGameComm's mOverlayTimeout to 1200 frames when there is a link
 * (cOVState_MULTI_PREEVENT_onUpdate closes the overlay when it runs out) and plays menu sound 0xE (cSSXAudio_MenuSound).
 */
void cOVState_MULTI_PREEVENT::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = 1200;
    }
    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), 0xE);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_MULTI_PREEVENT_onLoseFocus);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_StartEventWithNoStartGate(void* self);

/**
 * Loses focus on the two-player pre-event overlay: stops the online overlay timeout and calls cSSXAudio_StartEventWithNoStartGate.
 *
 * Sets cGameComm_mGameComm's mOverlayTimeout to -1 when there is a link, then calls cSSXAudio_StartEventWithNoStartGate on the sound system
 * (cAudioInterface_bxAudio()).
 */
void cOVState_MULTI_PREEVENT::onLoseFocus(cUIState*)
{
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = -1;
    }
    if (!PC_HOOK_HANDLED(event_music, 0)) // PC: a later drop-in heat's song starts at its GO (pc/net/dropin.cpp)
        cSSXAudio_StartEventWithNoStartGate(cAudioInterface_bxAudio());
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_MULTI_PREEVENT_onUpdate);
#ifdef SKIP_ASM
extern int cOVStateManager_mStatus;
extern "C" void* cOVState_onUpdate(void* self);

/**
 * Updates the two-player pre-event overlay and closes it when the online overlay timeout runs out.
 *
 * Runs cOVState_onUpdate; when cGameComm_mGameComm exists and its mOverlayTimeout has counted down to 0, sets it to -1
 * and cOVStateManager_mStatus to 1 (go to the next overlay).
 */
void cOVState_MULTI_PREEVENT::onUpdate()
{
    cOVState_onUpdate(this);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && gameComm->mOverlayTimeout == 0) {
        gameComm->mOverlayTimeout = -1;
        cOVStateManager_mStatus = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", getPeakChallengeEventName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_kT_EventPk1Race_b[];
extern char str_kT_EventPk2Race_b[];
extern char str_kT_EventAllPeakRace_b[];
extern char str_kT_EventPk1Jam_b[];
extern char str_kT_EventPk2Jam_b[];
extern char str_kT_EventAllPeakJam_b[];
struct sVEnt_1FD190 { short delta; short index; unsigned short* (*fn)(void*, int); };

// Looks up a localized string by the hash of its key (SSXApp->FELocale's virtual slot 4).
static inline unsigned short* sendHash_1FD190(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVEnt_1FD190* vt = (sVEnt_1FD190*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
#else
    return obj->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}
/**
 * Returns the localized name of a peak challenge event.
 *
 * Looks up the string through SSXApp->FELocale's virtual slot 4 by the hash of its key: 6 kT_EventPk1Race_b, 7
 * kT_EventPk2Race_b, 8 kT_EventAllPeakRace_b, 9 kT_EventPk1Jam_b, 10 kT_EventPk2Jam_b, 11 kT_EventAllPeakJam_b. The map
 * template (cUITemplate_MAP_setupMenus, cUITemplate_MAP_setupPeakGoals), cOVState_REWARDS_onGainTransition,
 * cOVState_TOPTIMES_onCreateScreen and cOVState_CHALLENGE_PREEVENT_onGainTransition use it.
 *
 * @param id  the event id, kGAMEEVENT_TIME_PEAK1 to kGAMEEVENT_POINTS_PEAK3 (cBENewRaceInterface_newRace's cGameEvent)
 * @return the 16-bit string, or 0 for any other id
 */
extern "C" unsigned short* getPeakChallengeEventName(int id)
{
    switch (id) {
    case kGAMEEVENT_TIME_PEAK1: return sendHash_1FD190(str_kT_EventPk1Race_b);
    case kGAMEEVENT_TIME_PEAK2: return sendHash_1FD190(str_kT_EventPk2Race_b);
    case kGAMEEVENT_TIME_PEAK3: return sendHash_1FD190(str_kT_EventAllPeakRace_b);
    case kGAMEEVENT_POINTS_PEAK1: return sendHash_1FD190(str_kT_EventPk1Jam_b);
    case kGAMEEVENT_POINTS_PEAK2: return sendHash_1FD190(str_kT_EventPk2Jam_b);
    case kGAMEEVENT_POINTS_PEAK3: return sendHash_1FD190(str_kT_EventAllPeakJam_b);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_CHALLENGE_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_MenuSound(void*, int);
extern char str_68rival_pre[];
extern char str_OV_darkblue[];

/**
 * Builds the rival-challenge pre-event overlay's screens.
 *
 * Adds the "68rival_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each, runs
 * cOVState_onCreateScreen and plays menu sound 0xE (cSSXAudio_MenuSound). The texts are filled in by cOVState_CHALLENGE_PREEVENT_onGainTransition.
 */
void cOVState_CHALLENGE_PREEVENT::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_68rival_pre), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    engine = (void*)mpEngine;
    screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_OV_darkblue), 0);
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cOVState_onCreateScreen(this);
    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), 0xE);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_CHALLENGE_PREEVENT_onGainTransition);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int cBELibrary_getCharacterID(int idx);
extern "C" int cBENewRaceInterface_getLocationID(void* iface);
extern "C" int cBENewRaceInterface_getRival(void* iface);
extern "C" char* cBECharacterInterface_getShortNameByCharacter(void* iface, int id, int a2);
extern "C" int cBENewPlayerInterface_isEventLocked(void* iface, int a1, int charId, int item);
extern "C" int cBERewardInterface_isPeakLocked(void* iface, int a1, int a2);
extern "C" void* fptoui(float x);
extern "C" void cUIText_setUnicodeStringWrap(void* obj, unsigned short* s);
// strcpy3 returns dst (the unit declares it void)
unsigned short* strcpy3_r(unsigned short* dst, char* src) __asm__("strcpy3");
extern char str_kT_TITLERivalChallenge[];
extern char str_kT_OVRCMNChallengeBy[];
extern char str_kT_HELPChalPeakRace[];
extern char str_kT_HELPChalPeakJam[];
extern char str_kT_HELPBeatChallengePeakRace[];
extern char str_timescoretobeat[];
extern char str_kT_HELPGetToBottomPoints[];
extern char str_kT_HELPBeatChallPeakJam[];
extern char str_kT_OVRCMNTimeToBeatColon[];
extern char str_pct_s_pct_s_l[];
extern char str_kT_HELPRaceToBottom[];
extern char str_kT_HELPBeatPostedTime[];
extern char str_kT_HELPBeatPostedTimePass[];
extern char str_kT_OVRCMNScoreToBeatColon[];
extern char str_pct_s_pct_d_c[];
extern char str_kT_HELPMakeWayDnSlope[];
extern char str_kT_HELPBeatPostedScore[];
extern char str_kT_HELPBeatPostedScorePass[];

struct sVE_1FD320 { short delta; short index; unsigned short* (*fn)(void*, int); };

static inline unsigned short* lookupString_1FD320(char* name)
{
    cFELocale* g = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVE_1FD320* vt = (sVE_1FD320*)VPTR_OF(cUILocaleInterface, g);
    void* t = vthis(g, vt[4]);
    return vt[4].fn(t, GetHashValue32(name));
#else
    return g->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

static inline int getField_1FD320(signed char* g, int off)
{
    return g[off];
}

static inline void* getObj_1FD320(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Fills the rival-challenge pre-event overlay's texts when its transition starts: title, challenger, objectives and
 * target.
 *
 * Only when @p firstTime is nonzero. Works from cBENewRaceInterface_newRace's cGameEvent (4 kGAMEEVENT_RIVALTIME, 5
 * kGAMEEVENT_RIVALPOINTS, 6-8 kGAMEEVENT_TIME_PEAK1-3, 9-11 kGAMEEVENT_POINTS_PEAK1-3). "name" first gets the player's
 * short character name, then (wrapped) the challenge line: kT_OVRCMNChallengeBy (events 4-5), kT_HELPChalPeakRace (6-8)
 * or kT_HELPChalPeakJam (9-11) formatted with the rival's name (cBECharacterInterface_getShortNameByCharacter of cBENewRaceInterface_getRival), which replaces it.
 * "title1" reads kT_TITLERivalChallenge; "title2" gets "<location> - <kT_cmnRaceCaps_b>" (event 4), "<location> - Jam"
 * (5) or the event name getPeakChallengeEventName (6-11).
 *
 * Objectives ("obj1", "obj2"): event 4 kT_HELPFirstToBottom and kT_HELPBeatChallengePeakRace, event 5
 * kT_HELPGetToBottomPoints and kT_HELPBeatChallPeakJam; both hide "obj2" and "bullet2" on kGAMEPATH_SINGLEEVENT or when
 * the peak event (6-8 for race, 9-11 for jam) of the current location (kLOCATION_ABC1, kLOCATION_DBC2, kLOCATION_EBC3)
 * is already unlocked
 * (cBENewPlayerInterface_isEventLocked), and hide "timescoretobeat". Events 6-8 show "<Time to beat:> <time>"
 * (kT_OVRCMNTimeToBeatColon and SSXApp->GameModeMan's uiTimeLimit / 60 as a time string, formatMinutesSeconds), with
 * kT_HELPRaceToBottom and kT_HELPBeatPostedTime, or kT_HELPBeatPostedTimePass while that peak (1 for event 6, 2 for
 * event 7) is still locked for the player (cBERewardInterface_isPeakLocked on BE interface 13; event 8 always uses the plain text).
 * Events 9-11 do the same with kT_OVRCMNScoreToBeatColon and uiPointTarget, kT_HELPMakeWayDnSlope and
 * kT_HELPBeatPostedScore(Pass).
 *
 * @param firstTime  nonzero on the transition the texts are filled for (the first-time flag)
 * @return always false
 */
bool cOVState_CHALLENGE_PREEVENT::onGainTransition(int firstTime)
{
    unsigned short out[304];
    unsigned short fmt[0x18];
    unsigned short title[0x18];
    unsigned short name[0x20];
    unsigned short line[400];
    unsigned short num[0x20];
    unsigned short text[304];
    if (firstTime != 0) {
        void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
        void* iface0 = cBE_getInterface_Fv(cBE_getBE(), 0);
        void* iface2 = cBE_getInterface_Fv(cBE_getBE(), 2);
        void* iface13 = cBE_getInterface_Fv(cBE_getBE(), 13);
        cGameModeMan* stats = SSXApp->GameModeMan;
        int mode = getField_1FD320((signed char*)&cBENewRaceInterface_newRace, 74);
        void* widget = getObj_1FD320(this, str_name);
        cUIText_setAsciiString((cUIText*)widget, cBECharacterInterface_getShortName(iface2, cBENewPlayerInterface_getHumanRider(iface1, 0)));
        widget = getObj_1FD320(this, str_title2);
        switch (mode) {
        case kGAMEEVENT_RIVALTIME:
            strcpy3_r(title, cBENewRaceInterface_getLocationName1(iface0));
            strcpy3_r(fmt, (char*)str_pct_s_pct_s_k);
            sprintf1(out, fmt, title, lookupString_1FD320(str_kT_cmnRaceCaps_b));
            cUIText_setUnicodeString(widget, out);
            break;
        case kGAMEEVENT_RIVALPOINTS:
            strcpy3_r(title, cBENewRaceInterface_getLocationName1(iface0));
            strcpy3_r(fmt, (char*)str_pct_s_Jam_b);
            sprintf1(out, fmt, title);
            cUIText_setUnicodeString(widget, out);
            break;
        case kGAMEEVENT_TIME_PEAK1:
        case kGAMEEVENT_TIME_PEAK2:
        case kGAMEEVENT_TIME_PEAK3:
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3:
            cUIText_setUnicodeString(widget, getPeakChallengeEventName(mode));
            break;
        }
        cUIText* statusA = (cUIText*)getObj_1FD320(this, str_obj1);
        cUIText* statusB = (cUIText*)getObj_1FD320(this, str_obj2);
        widget = getObj_1FD320(this, str_title1);
        cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_TITLERivalChallenge));
        strcpy3_r(name, cBECharacterInterface_getShortNameByCharacter(iface2, cBENewRaceInterface_getRival(iface0), 0));
        unsigned short* lineFmt;
        if (mode >= 4 && mode <= 5)
            lineFmt = lookupString_1FD320(str_kT_OVRCMNChallengeBy);
        else if (mode >= 6 && mode <= 8)
            lineFmt = lookupString_1FD320(str_kT_HELPChalPeakRace);
        else
            lineFmt = lookupString_1FD320(str_kT_HELPChalPeakJam);
        sprintf1(line, lineFmt, name);
        cUIText_setUnicodeStringWrap(getObj_1FD320(this, str_name), line);
        switch (mode) {
        case kGAMEEVENT_RIVALTIME:
            statusA->setUnicodeStringByID(GetHashValue32(str_kT_HELPFirstToBottom));
            statusB->setUnicodeStringByID(GetHashValue32(str_kT_HELPBeatChallengePeakRace));
            if (getField_1FD320((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_SINGLEEVENT
                || (cBENewRaceInterface_getLocationID(iface0) == kLOCATION_ABC1
                    && !cBENewPlayerInterface_isEventLocked(iface1, 0, cBELibrary_getCharacterID(0), 6))
                || (cBENewRaceInterface_getLocationID(iface0) == kLOCATION_DBC2
                    && !cBENewPlayerInterface_isEventLocked(iface1, 0, cBELibrary_getCharacterID(0), 7))
                || (cBENewRaceInterface_getLocationID(iface0) == kLOCATION_EBC3
                    && !cBENewPlayerInterface_isEventLocked(iface1, 0, cBELibrary_getCharacterID(0), 8))) {
                cUIState_hideObjSafe(this, str_obj2);
                cUIState_hideObjSafe(this, str_bullet2);
            }
            cUIState_hideObjSafe(this, str_timescoretobeat);
            break;
        case kGAMEEVENT_RIVALPOINTS:
            statusA->setUnicodeStringByID(GetHashValue32(str_kT_HELPGetToBottomPoints));
            statusB->setUnicodeStringByID(GetHashValue32(str_kT_HELPBeatChallPeakJam));
            if (getField_1FD320((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_SINGLEEVENT
                || (cBENewRaceInterface_getLocationID(iface0) == kLOCATION_ABC1
                    && !cBENewPlayerInterface_isEventLocked(iface1, 0, cBELibrary_getCharacterID(0), 9))
                || (cBENewRaceInterface_getLocationID(iface0) == kLOCATION_DBC2
                    && !cBENewPlayerInterface_isEventLocked(iface1, 0, cBELibrary_getCharacterID(0), 10))
                || (cBENewRaceInterface_getLocationID(iface0) == kLOCATION_EBC3
                    && !cBENewPlayerInterface_isEventLocked(iface1, 0, cBELibrary_getCharacterID(0), 11))) {
                cUIState_hideObjSafe(this, str_obj2);
                cUIState_hideObjSafe(this, str_bullet2);
            }
            cUIState_hideObjSafe(this, str_timescoretobeat);
            break;
        case kGAMEEVENT_TIME_PEAK1:
        case kGAMEEVENT_TIME_PEAK2:
        case kGAMEEVENT_TIME_PEAK3: {
            widget = getObj_1FD320(this, str_timescoretobeat);
            float mins = (float)stats->uiTimeLimit * 0.01666666753590107f;
            void* wholeSeconds = fptoui(mins);
            strcpy3_r(num, formatMinutesSeconds(wholeSeconds));
            unsigned short* labelText = lookupString_1FD320(str_kT_OVRCMNTimeToBeatColon);
            strcpy3_r(title, str_pct_s_pct_s_l);
            sprintf1(text, title, labelText, num);
            cUIText_setUnicodeStringWrap(widget, text);
            statusA->setUnicodeStringByID(GetHashValue32(str_kT_HELPRaceToBottom));
            if (mode == kGAMEEVENT_TIME_PEAK3
                || (mode == kGAMEEVENT_TIME_PEAK2 && !cBERewardInterface_isPeakLocked(iface13, 0, 2))
                || (mode == kGAMEEVENT_TIME_PEAK1 && !cBERewardInterface_isPeakLocked(iface13, 0, 1)))
                statusB->setUnicodeStringByID(GetHashValue32(str_kT_HELPBeatPostedTime));
            else
                statusB->setUnicodeStringByID(GetHashValue32(str_kT_HELPBeatPostedTimePass));
            break;
        }
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3: {
            int n = (int)stats->uiPointTarget;
            unsigned short* labelText = lookupString_1FD320(str_kT_OVRCMNScoreToBeatColon);
            strcpy3_r(title, str_pct_s_pct_d_c);
            sprintf1(num, title, labelText, n);
            cUIText_setUnicodeStringWrap(getObj_1FD320(this, str_timescoretobeat), num);
            statusA->setUnicodeStringByID(GetHashValue32(str_kT_HELPMakeWayDnSlope));
            if (mode == kGAMEEVENT_POINTS_PEAK3
                || (mode == kGAMEEVENT_POINTS_PEAK2 && !cBERewardInterface_isPeakLocked(iface13, 0, 2))
                || (mode == kGAMEEVENT_POINTS_PEAK1 && !cBERewardInterface_isPeakLocked(iface13, 0, 1)))
                statusB->setUnicodeStringByID(GetHashValue32(str_kT_HELPBeatPostedScore));
            else
                statusB->setUnicodeStringByID(GetHashValue32(str_kT_HELPBeatPostedScorePass));
            break;
        }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_CHALLENGE_PREEVENT_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers the rival-challenge pre-event overlay's menu events: feedback 0x101 (animation and sound) for kONNEXT,
 * else 0.
 *
 * @param menu  the menu (unused)
 * @param event  the menu event (tUIMenuEvent)
 * @return 0x101 for kONNEXT, 0 otherwise
 */
int cOVState_CHALLENGE_PREEVENT::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_CHALLENGE_PREEVENT_onWidgetEvent);
#ifdef SKIP_ASM

extern "C" void cSSXAudio_StartEventWithNoStartGate(void* snd);

/**
 * Starts the rival challenge when the pre-event overlay's button is selected.
 *
 * On kONNEXT (select) with a widget: sets cOVStateManager_mStatus to 3 (close the overlay), sets mOverlayDone of
 * the current game state (SSXApp->Game->mCurrentState) to 1 as the overlay manager does to let the game state continue,
 * calls cSSXAudio_StartEventWithNoStartGate on the sound system (cAudioInterface_bxAudio()) and pops the top state of
 * the engine's state stack (cUIStateStack_pop(&mpEngine->mStateStack, 1)).
 *
 * @param widget  the widget the event is for; nothing happens when it is null
 * @param event  the widget event
 */
void cOVState_CHALLENGE_PREEVENT::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget != 0 && event == cUIState::kONNEXT) {
        cOVStateManager_mStatus = 3;
        (((SSXApp)->Game)->mCurrentState)->mOverlayDone = 1;
        cSSXAudio_StartEventWithNoStartGate(cAudioInterface_bxAudio());
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_cOVState_SAVEREPLAY);
#ifdef SKIP_ASM

/**
 * Constructs the save-replay memory-card overlay.
 *
 * Runs the 4-argument cFEMemCard constructor cFEMemCard_cFEMemCard with iType 1 (replay), installs this class's vtable
 * cOVState_SAVEREPLAY_vtbl and clears +0x22C (mIsHidden in On Tour, the hideActionButtons state). The overlay factory
 * (cOVStateManager_triggerOverlay, cOVStateManager_triggerPopup) builds it in 628 bytes for overlay type 18.
 *
 * @param engine  the UI engine (On Tour pEngine)
 * @param ovStateId  the overlay id, 18 (On Tour tOVStateEnum eOVState)
 */
cOVState_SAVEREPLAY::cOVState_SAVEREPLAY(cUIEngine* engine, tOVStateEnum ovStateId) : cFEMemCard(engine, 1, ovStateId)
{
    mIsHidden = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_onCreateScreen);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cUIEngine_addScreenByHashName_DC30(void* engine, void* owner, int hash, int a3) __asm__("cUIEngine_addScreenByHashName");
extern "C" void* cUIScreen_playFrame_DC30(void* self, unsigned short frame, int flag) __asm__("cUIScreen_playFrame");
extern "C" cUIThing* cUIScreen_getObjectByHashName_DC30(void* self, int hash) __asm__("cUIScreen_getObjectByHashName");
extern "C" void cOVState_onCreateScreen_DC30(void* self) __asm__("cOVState_onCreateScreen");
extern int cPauseState_Flags;
extern int cPauseState_StackIdx;
extern int cPauseState_Stack[];
extern int cPauseState_FlagsTable[];
extern char str_empty_e[];
extern char str_119Save_Replay[];
extern char str_1percentage_b[];
extern char str_title_Save_Replay[];
extern char str_title_Save_Records[];
extern char str_helptext01[];
extern char str_Memory_card_info[];
extern char str_pct_dmemory_card_b[];
extern char str_OV_darkblue[];

static inline cUIThing* getObj_DC30(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName_DC30(self->mpScreen, GetHashValue32(name));
}

/**
 * Builds the save-replay overlay's screen, pushes pause state 2 and runs the base overlay setup.
 *
 * Adds the "119Save_Replay" screen (kept in mpScreen); when it exists, plays frame 0, clears "1percentage_b" and
 * "Memory_card_info", shows "title_Save_Replay", hides "title_Save_Records" and "helptext01", and stores 0..3 in the
 * mMiscData of "1memory_card_b".."4memory_card_b". Adds the "OV_darkblue" backdrop, pushes pause state 2
 * (cPauseState_Stack[++cPauseState_StackIdx] = 2, cPauseState_Flags = cPauseState_FlagsTable[2]) and runs cOVState_onCreateScreen. The `//` note
 * above calls this a device-select overlay that pushes its menu state; it pushes the pause state.
 */
void cOVState_SAVEREPLAY::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName_DC30(engine, ((char*)this), GetHashValue32(str_119Save_Replay), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIThing* widget;
        cUIScreen_playFrame_DC30(screen, 0, 0);
        widget = getObj_DC30(this, str_1percentage_b);
        cUIText_setAsciiString((cUIText*)widget, str_empty_e);
        widget = getObj_DC30(this, str_title_Save_Replay);
        widget->setVisible(1);
        widget = getObj_DC30(this, str_title_Save_Records);
        widget->setVisible(0);
        widget = getObj_DC30(this, str_helptext01);
        widget->setVisible(0);
        widget = getObj_DC30(this, str_Memory_card_info);
        cUIText_setAsciiString((cUIText*)widget, str_empty_e);
        char name[0x20];
        for (int i = 1; i < 5; i++) {
            sprintf(name, str_pct_dmemory_card_b, i);
            widget = getObj_DC30(this, name);
            widget->mMiscData = i - 1;
        }
    }
    engine = (void*)mpEngine;
    screen = cUIEngine_addScreenByHashName_DC30(engine, ((char*)this), GetHashValue32(str_OV_darkblue), 0);
    if (screen != 0) {
        cUIScreen_playFrame_DC30(screen, 0, 0);
    }
    cPauseState_Stack[++cPauseState_StackIdx] = 2;
    cPauseState_Flags = cPauseState_FlagsTable[2];
    cOVState_onCreateScreen_DC30(((char*)this));
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_onDestroyScreen);
#ifdef SKIP_ASM
extern int cPauseState_StackIdx;
extern int cPauseState_Flags;
extern int cPauseState_Stack[];
extern int cPauseState_FlagsTable[];
void cReplay_purgeSave(void* self) __asm__("cReplay_purgeSave__FPv");
extern "C" void cFEMemCard_onDestroyScreen(void* self);
extern "C" void cReplay_startReplay(void* self, void* a1, int a2, int a3);

/**
 * Tears down the save-replay overlay and restarts the replay.
 *
 * When a replay save buffer is still held (+0x1C8, On Tour mIsReplayAlloc) it releases it (cReplay_purgeSave on
 * SSXApp->Game->Replay, On Tour cReplay::purgeSave) and clears the flag. Pops the pause state (cPauseState_Flags =
 * cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]]), runs cFEMemCard_onDestroyScreen and restarts playback with
 * cReplay_startReplay(Replay, 0, 0, 0).
 */
void cOVState_SAVEREPLAY::onDestroyScreen()
{
    if (mIsReplayAlloc == true) {
        cReplay_purgeSave(SSXApp->Game->Replay);
        mIsReplayAlloc = 0;
    }
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
    cFEMemCard_onDestroyScreen(this);
    cReplay_startReplay(SSXApp->Game->Replay, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_updateDone);
#ifdef SKIP_ASM
extern "C" void cUIStateStack_popToStateInclusive(void* self);

/**
 * Finishes the save-replay overlay once: pops the UI state stack down to it.
 *
 * When +0x1AC (On Tour mIsDone) is still 0 it calls cUIStateStack_popToStateInclusive(mpEngine + 0x18) (On Tour
 * cUIStateStack::popToStateInclusive); then sets +0x1AC to 1.
 */
void cOVState_SAVEREPLAY::updateDone()
{
    if (mIsDone == 0) {
        cUIStateStack_popToStateInclusive(&mpEngine->mStateStack);
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_displayStatus);
#ifdef SKIP_ASM
struct sVE_DF40 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

extern "C" void cFEMemCard_callbackDisplayNoCards();
extern "C" int cFEMemCard_checkNextAvailableDevice(void* self, void* mp, int dev, int a3);
extern "C" void cMCOverlayManager_GetDeviceDisplayString(void* mp, int dev, unsigned short* buf, int len);
extern "C" void cUIText_setUnicodeStringWrap(void* obj, unsigned short* s);
extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);
extern "C" void* cSSXApp_getMCManager(void* self);
extern char str_1percentage_b[];
extern char str_Memory_card_info[];
extern char str_pct_dmemory_card_b[];
extern char str_kT_MEMEmpty_b[];
extern char str_arrw_left_b[];
extern char str_arrw_right_b[];

static inline cUIText* getObj_DF40(cUIState* self, char* name)
{
    return (cUIText*)cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Refreshes the save-replay overlay's device panel: card name, free space, the four save slots and the device arrows.
 *
 * Works on the memory-card manager (cSSXApp_getMCManager). When cFEMemCard_displayFileOK (vtable slot 42) reports the card can be
 * shown, a missing card (mpMemCard slot 53, cPS2MemCard_IsAvailable on the current device) shows the no-cards message
 * (cFEMemCard_callbackDisplayNoCards), else the screen moves to display state 3 (cFEMemCard_triggerDisplayState) unless already there. When
 * slot 42 still holds, it re-highlights the menu (cFEMemCard_setMenuHighlight), writes the selected device's label
 * (cMCOverlayManager_GetDeviceDisplayString on mSelectedDevice) into "Memory_card_info", puts the free-space text
 * (mpMemCard slot 64) into "1percentage_b" and hides it. It looks up kT_MEMEmpty_b and drops the result.
 *
 * Each of "1memory_card_b".."4memory_card_b" gets its file slot's title (mpMemCard slot 14, cPS2MemCard_GetTitleString,
 * through the buffer at +0x230). An empty slot (no cPS2MemCard_HasFileName, not cPS2MemCard_IsFileSlotDisabled) on a
 * formatted card (slot 55) is live only if it is the first such one; later empty ones are static. A slot with a save is
 * live when the device is usable (slot 54) and the slot is not disabled; anything else is static. Static means
 * setStatic(1) and vtable slot 25 (cUIText_setUseStaticColour) 1. "arrw_left_b" / "arrw_right_b" are shown when
 * cFEMemCard_checkNextAvailableDevice finds a device that way. When the display state (+0x214) is not 3, all four slots
 * end up static with the normal colour.
 */
void cOVState_SAVEREPLAY::displayStatus()
{
    unsigned short buf[800];
    char name[0x40];
    cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
    if (displayFileOK()) {
        if (!mp->mpMemCard->IsAvailable1()) {
            cFEMemCard_callbackDisplayNoCards();
        } else if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
            triggerDisplayState(cFEMemCard::kDISPLAY_ON);
        }
    }
    if (displayFileOK()) {
        int sel = 0;
        setMenuHighlight();
        cMCOverlayManager_GetDeviceDisplayString(mp, mp->mSelectedDevice, buf, 800);
        cUIText_setUnicodeStringWrap(getObj_DF40(this, str_Memory_card_info), buf);
        cUIText* widget = getObj_DF40(this, str_1percentage_b);
        mp->mpMemCard->GetStatus(buf);
        cUIText_setUnicodeString(widget, buf);
        widget->setVisible(0);
        cFELocale* localeObj = SSXApp->FELocale;
#if RETAIL_VTABLES
        sVE_DF40* vt = (sVE_DF40*)VPTR_OF(cUILocaleInterface, localeObj);
        void* localeThis = vthis(localeObj, vt[4]);
        vt[4].fn(localeThis, GetHashValue32(str_kT_MEMEmpty_b));
#else
        localeObj->getStringByHash(GetHashValue32(str_kT_MEMEmpty_b));
#endif /* RETAIL_VTABLES */
        for (int i = 1; i < 5; i++) {
            sprintf(name, str_pct_dmemory_card_b, i);
            widget = getObj_DF40(this, name);
            mp->mpMemCard->GetTitleString(i - 1, (unsigned short*)&mTitle);
            cUIText_setUnicodeString(widget, (unsigned short*)((char*)&mTitle));
            if (!mp->mpMemCard->HasFileName(i - 1) && !mp->mpMemCard->IsFileSlotDisabled(i - 1)
                && mp->mpMemCard->IsFormatted()) {
                if (sel == 0) {
                    sel = 1;
                    widget->setUseStaticColour(0);
                    widget->setStatic(0);
                } else {
                    widget->setUseStaticColour(1);
                    widget->setStatic(1);
                }
            } else if (mp->mpMemCard->IsActionable(mp->mSelectedDevice)) {
                if (mp->mpMemCard->IsFileSlotDisabled(i - 1)) {
                    widget->setStatic(1);
                    widget->setUseStaticColour(1);
                } else {
                    widget->setStatic(0);
                    widget->setUseStaticColour(0);
                }
            } else {
                widget->setUseStaticColour(1);
                widget->setStatic(1);
            }
        }
        if (cFEMemCard_checkNextAvailableDevice(this, mp, mp->mSelectedDevice, 1)
            == cFEMemCard::kNoNextDevice)
            getObj_DF40(this, str_arrw_left_b)->setVisible(0);
        else
            getObj_DF40(this, str_arrw_left_b)->setVisible(1);
        if (cFEMemCard_checkNextAvailableDevice(this, mp, mp->mSelectedDevice, 0)
            == cFEMemCard::kNoNextDevice)
            getObj_DF40(this, str_arrw_right_b)->setVisible(0);
        else
            getObj_DF40(this, str_arrw_right_b)->setVisible(1);
    }
    if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
        for (int i = 1; i < 5; i++) {
            sprintf(name, str_pct_dmemory_card_b, i);
            cUIText* widget = getObj_DF40(this, name);
            widget->setUseStaticColour(0);
            widget->setStatic(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_hideActionButtons);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_ps2x_b[];
extern char str_x_save[];
extern char str_o_delete[];
extern char str_ps2sq_b[];

/**
 * Hides or shows all four action buttons of the save-replay overlay.
 *
 * Only acts when @p on differs from +0x22C (On Tour mIsHidden): sets "ps2x_b", "x_save", "o_delete" and "ps2sq_b"
 * visible when @p on is false and hidden when true, then stores @p on at +0x22C.
 *
 * @param on  true to hide the buttons
 */
void cOVState_SAVEREPLAY::hideActionButtons(bool on)
{
    if (mIsHidden != on) {
        int off = !on;
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2x_b))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_x_save))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_o_delete))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2sq_b))->setVisible(off);
        mIsHidden = on;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_hideDeleteButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_o_delete[];
extern char str_ps2sq_b[];

/**
 * Hides or shows the save-replay overlay's delete button.
 *
 * Sets "o_delete" and "ps2sq_b" visible when @p on is false and hidden when true, and stores !@p on at +0x220 (On Tour
 * mDeleteButtonActive).
 *
 * @param on  true to hide the button
 */
void cOVState_SAVEREPLAY::hideDeleteButton(bool on)
{
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_o_delete))->setVisible(!on);
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2sq_b))->setVisible(!on);
    mDeleteButtonActive = !on;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_hideMainButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_ps2x_b[];
extern char str_x_save[];

/**
 * Hides or shows the save-replay overlay's save button.
 *
 * Sets "ps2x_b" and "x_save" visible when @p on is false and hidden when true, and stores !@p on at +0x224 (On Tour
 * mMainButtonActive). @p loadBlocked is ignored.
 *
 * @param loadBlocked  whether the load button should be hidden (unused: the screen has no load button)
 * @param on  true to hide the save button
 */
void cOVState_SAVEREPLAY::hideMainButton(bool loadBlocked, bool on)
{
    cUIThing* xButton = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2x_b));
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_x_save))->setVisible(!on);
    mMainButtonActive = !on;
    xButton->setVisible(!on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cSSXApp_getMCManager(void* self);
extern "C" void cMCOverlayManager_writeSetFileType(void* self, int a, int b);
void cReplay_purgeSave(void* self) __asm__("cReplay_purgeSave__FPv");
// PORT: the unit declares cMCOverlayManager_SetAction as returning void*; this caller ignores the result (void view by
// asm label).
extern "C" void cMCOverlayManager_SetAction_v(void* self, int mode) __asm__("cMCOverlayManager_SetAction");

/**
 * Handles the save-replay overlay's file-slot buttons: save to a slot, back out, or ask to delete a save.
 *
 * Ignores events without a widget or while busy (+0x1A8, mIsProcessing). kONNEXT (select), when the screen is not
 * leaving (mState +0x1C0 != kDONE) and the display state (+0x214) is kDISPLAY_ON: stores the widget's slot (miMiscData)
 * in +0x1C4 (mSlot) and the manager's mFileCursor, releases a held replay buffer (+0x1C8, cReplay_purgeSave on the
 * replay), starts the replay save with cMCOverlayManager_writeSetFileType(manager, 0, -1) (On Tour writeSetFileType,
 * file type 0 = replay), and sets mIsProcessing, mIsSavePressed (+0x1DC) and mState 3 (kSAVING). kONPREV (back) sets
 * mIsCancelPressed (+0x1E4), resets the manager to state 0 (vtable slot 1, cMCOverlayManager_SetState) when mState is
 * kSTART, kCHECKING or kSKIP, and sets mState kDONE. kONOPTION, on a usable device (mpMemCard slot 54) in mState
 * kCHECKING for a slot holding a save (cPS2MemCard_HasFileName): mIsProcessing, mState kDELETING,
 * cMCOverlayManager_SetAction(0) and manager state 0x18 (On Tour kMCOverlay_DeleteConfirm).
 *
 * @param msg  the widget the event is for (its mMiscData is the file slot)
 * @param type  the widget event: kONNEXT select, kONPREV back, kONOPTION delete
 */
void cOVState_SAVEREPLAY::onWidgetEvent(cUIThing* msg, unsigned int type)
{
    if (msg == 0)
        return;
    if (mIsProcessing != 0)
        return;
    switch (type)
    {
    case cUIState::kONNEXT:
    {
        int one = 1;
        if (mState == cFEMemCard::kDONE)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        int st = mScreenStatus;
        if (st != cFEMemCard::kDISPLAY_ON)
            return;
        int fileSlot = msg->mMiscData;
        mSlot = fileSlot;
        mp->mFileCursor = fileSlot;
        mIsProcessing = one;
        if (mIsReplayAlloc == one)
        {
            cReplay_purgeSave(SSXApp->Game->Replay);
            mIsReplayAlloc = 0;
        }
        cMCOverlayManager_writeSetFileType(mp, 0, -1);
        mIsSavePressed = one;
        mIsProcessing = one;
        mState = st;
        break;
    }
    case cUIState::kONPREV:
    {
        cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        if (mIsProcessing == true)
            return;
        int cardState = mState;
        if (cardState == cFEMemCard::kDONE)
            return;
        mIsCancelPressed = 1;
        if (cardState == cFEMemCard::kSTART || cardState == cFEMemCard::kSKIP || cardState == cFEMemCard::kCHECKING)
            mp->SetState(0);
        mState = cFEMemCard::kDONE;
        break;
    }
    case cUIState::kONOPTION:
    {
        int one = 1;
        if (mState == cFEMemCard::kDONE)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        if (!mp->mpMemCard->IsActionable(mp->mSelectedDevice))
            return;
        int fileSlot = msg->mMiscData;
        mSlot = fileSlot;
        mp->mFileCursor = fileSlot;
        int cardState = mState;
        if (cardState != one)
            return;
        if (!mp->mpMemCard->HasFileName(mSlot))
            return;
        mIsProcessing = cardState;
        mState = cFEMemCard::kDELETING;
        cMCOverlayManager_SetAction_v(mp, 0);
        mp->SetState(0x18);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEREPLAY_onPopupEvent);
#ifdef SKIP_ASM
void cReplay_purgeSave(void* self) __asm__("cReplay_purgeSave__FPv");
extern "C" void cFEMemCard_onPopupEvent(void* self, void* a1, int key);

/**
 * Handles the save-replay overlay's popup events: frees the replay buffer once the save-done popup closes.
 *
 * On kONPOPUPDESTROY while the popup type (+0x19C, mPopupType) is kPOP_SAVEDONE, releases the replay save buffer
 * (cReplay_purgeSave on SSXApp->Game->Replay) and clears +0x1C8 (mIsReplayAlloc); then hands every event to the memory-card
 * base handler cFEMemCard_onPopupEvent.
 *
 * @param popup  the popup state that sent the event
 * @param key  the popup event
 */
void cOVState_SAVEREPLAY::onPopupEvent(cUIState* popup, unsigned int key)
{
    if (key == cUIState::kONPOPUPDESTROY) {
        if (mPopupType == cFEMemCard::kPOP_SAVEDONE) {
            cReplay_purgeSave(SSXApp->Game->Replay);
            mIsReplayAlloc = 0;
        }
    }
    cFEMemCard_onPopupEvent(this, popup, key);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_cOVState_SAVEOPTIONS);
#ifdef SKIP_ASM

/**
 * Constructs the save-records memory-card overlay.
 *
 * Runs the 4-argument cFEMemCard constructor cFEMemCard_cFEMemCard with iType 2 (settings), installs this class's vtable
 * cOVState_SAVEOPTIONS_vtbl and clears +0x22C (mIsHidden in On Tour). The overlay factory (cOVStateManager_triggerOverlay,
 * cOVStateManager_triggerPopup) builds it in 628 bytes for overlay type 19.
 *
 * @param engine  the UI engine (On Tour pEngine)
 * @param ovStateId  the overlay id, 19 (On Tour tOVStateEnum eOVState)
 */
cOVState_SAVEOPTIONS::cOVState_SAVEOPTIONS(cUIEngine* engine, tOVStateEnum ovStateId) : cFEMemCard(engine, 2, ovStateId)
{
    mIsHidden = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
struct cUIText;
void cUIText_setAsciiString(cUIText* text, const char* s) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_OV_darkblue[];
extern char str_helptext01[];
extern char str_119Save_Replay[];
extern char str_1percentage_b[];
extern char str_title_Save_Replay[];
extern char str_title_Save_Records[];
extern char str_Memory_card_info[];
extern char str_pct_dmemory_card_b[];
extern char str_pct_d_j[];
extern char str_empty_e[];

// The engine is read through this inline: reading self->mpEngine in the call reorders the prologue against retail.
static inline cUIEngine* engine_1FE9A8(cUIState* self)
{
    return self->mpEngine;
}

/**
 * Builds the save-records overlay's screen: one save slot under the "Save Records" title.
 *
 * Adds the shared "119Save_Replay" screen (kept in mpScreen); when it exists, plays frame 0, clears "1percentage_b" and
 * "Memory_card_info", hides "title_Save_Replay" and shows "title_Save_Records" and "helptext01". Slot "1memory_card_b"
 * gets mMiscData 0; "2memory_card_b".."4memory_card_b" are made static and hidden, as are their number labels
 * "2".."4". Adds the "OV_darkblue" backdrop and runs cOVState_onCreateScreen.
 */
void cOVState_SAVEOPTIONS::onCreateScreen()
{
    void* scr = cUIEngine_addScreenByHashName(engine_1FE9A8(this), this, GetHashValue32(str_119Save_Replay), 0);
    mpScreen = (cUIScreen*)scr;
    if (scr != 0) {
        cUIScreen_playFrame(scr, 0, 0);
        cUIText_setAsciiString(
            (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_1percentage_b)), str_empty_e);
        cUIThing* widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_title_Save_Replay));
        widget->setVisible(0);
        widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_title_Save_Records));
        widget->setVisible(1);
        widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_helptext01));
        widget->setVisible(1);
        cUIText_setAsciiString(
            (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Memory_card_info)), str_empty_e);
        for (int i = 1; i < 5; i++) {
            char buf[0x20];
            sprintf(buf, str_pct_dmemory_card_b, i);
            widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(buf));
            if (i == 1) {
                widget->mMiscData = 0;
            } else {
                widget->setStatic(1);
                widget->setVisible(0);
            }
            sprintf(buf, str_pct_d_j, i);
            widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(buf));
            if (i >= 2)
                widget->setVisible(0);
        }
    }
    void* backdrop = cUIEngine_addScreenByHashName(engine_1FE9A8(this), this, GetHashValue32(str_OV_darkblue), 0);
    if (backdrop != 0)
        cUIScreen_playFrame(backdrop, 0, 0);
    cOVState_onCreateScreen(((char*)this));
}
#endif

extern "C" void cFEMemCard_onDestroyScreen(void* self);

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_onDestroyScreen__FPv);
#ifdef SKIP_ASM
/**
 * Tears down the save-records overlay: runs cFEMemCard_onDestroyScreen.
 */
void cOVState::SAVEOPTIONS_onDestroyScreen()
{
    cFEMemCard_onDestroyScreen(this);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_updateDone);
#ifdef SKIP_ASM
extern "C" void cUIStateStack_popToStateInclusive(void* self);

/**
 * Finishes the save-records overlay once: pops the UI state stack down to it.
 *
 * When +0x1AC (On Tour mIsDone) is still 0 it calls cUIStateStack_popToStateInclusive(mpEngine + 0x18) (On Tour
 * cUIStateStack::popToStateInclusive); then sets +0x1AC to 1.
 */
void cOVState_SAVEOPTIONS::updateDone()
{
    if (mIsDone == 0) {
        cUIStateStack_popToStateInclusive(&mpEngine->mStateStack);
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_displayStatus);
#ifdef SKIP_ASM
struct sVE_ECA0 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

extern "C" void cFEMemCard_callbackDisplayNoCards();
extern "C" int cFEMemCard_checkNextAvailableDevice(void* self, void* mp, int dev, int a3);
extern "C" void cMCOverlayManager_GetDeviceDisplayString(void* mp, int dev, unsigned short* buf, int len);
extern "C" void cUIText_setUnicodeStringWrap(void* obj, unsigned short* s);
extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);
extern "C" void* cSSXApp_getMCManager(void* self);
extern char str_1percentage_b[];
extern char str_Memory_card_info[];
extern char str_pct_dmemory_card_b[];
extern char str_kT_MEMEmpty_b[];
extern char str_arrw_left_b[];
extern char str_arrw_right_b[];

static inline cUIText* getObj_ECA0(cUIState* self, char* name)
{
    return (cUIText*)cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Refreshes the save-records overlay's device panel: card name, free space, its one save slot and the device arrows.
 *
 * The single-slot form of cOVState_SAVEREPLAY_displayStatus. When cFEMemCard_displayFileOK (vtable slot 42) reports the card can be shown, a missing
 * card (mpMemCard slot 53) shows the no-cards message (cFEMemCard_callbackDisplayNoCards), else the screen moves to display state 3
 * (cFEMemCard_triggerDisplayState) unless already there. When slot 42 still holds, it re-highlights the menu
 * (cFEMemCard_setMenuHighlight), writes the selected device's label into "Memory_card_info" and the free-space text
 * into "1percentage_b" (then hidden), and looks up kT_MEMEmpty_b without using it. "1memory_card_b" gets file slot 0's
 * title (cPS2MemCard_GetTitleString, through +0x230) and is live when empty on a formatted card, or when it holds a
 * save on a usable device and is not disabled; otherwise static (setStatic(1), slot 25 cUIText_setUseStaticColour 1).
 * The device arrows follow cFEMemCard_checkNextAvailableDevice. Outside display state 3 (+0x214) the slot ends up
 * static with the normal colour.
 */
void cOVState_SAVEOPTIONS::displayStatus()
{
    unsigned short buf[800];
    char name[0x40];
    cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
    if (displayFileOK()) {
        if (!mp->mpMemCard->IsAvailable1()) {
            cFEMemCard_callbackDisplayNoCards();
        } else if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
            triggerDisplayState(cFEMemCard::kDISPLAY_ON);
        }
    }
    if (displayFileOK()) {
        setMenuHighlight();
        cMCOverlayManager_GetDeviceDisplayString(mp, mp->mSelectedDevice, buf, 800);
        cUIText_setUnicodeStringWrap(getObj_ECA0(this, str_Memory_card_info), buf);
        cUIText* widget = getObj_ECA0(this, str_1percentage_b);
        mp->mpMemCard->GetStatus(buf);
        cUIText_setUnicodeString(widget, buf);
        widget->setVisible(0);
        cFELocale* localeObj = SSXApp->FELocale;
#if RETAIL_VTABLES
        sVE_ECA0* vt = (sVE_ECA0*)VPTR_OF(cUILocaleInterface, localeObj);
        void* localeThis = vthis(localeObj, vt[4]);
        vt[4].fn(localeThis, GetHashValue32(str_kT_MEMEmpty_b));
#else
        localeObj->getStringByHash(GetHashValue32(str_kT_MEMEmpty_b));
#endif /* RETAIL_VTABLES */
        sprintf(name, str_pct_dmemory_card_b, 1);
        widget = getObj_ECA0(this, name);
        mp->mpMemCard->GetTitleString(0, (unsigned short*)&mTitle);
        cUIText_setUnicodeString(widget, (unsigned short*)((char*)&mTitle));
        if (!mp->mpMemCard->HasFileName(0) && !mp->mpMemCard->IsFileSlotDisabled(0)
            && mp->mpMemCard->IsFormatted()) {
            widget->setUseStaticColour(0);
            widget->setStatic(0);
        } else if (mp->mpMemCard->IsActionable(mp->mSelectedDevice)) {
            if (mp->mpMemCard->IsFileSlotDisabled(0)) {
                widget->setStatic(1);
                widget->setUseStaticColour(1);
            } else {
                widget->setStatic(0);
                widget->setUseStaticColour(0);
            }
        } else {
            widget->setUseStaticColour(1);
            widget->setStatic(1);
        }
        if (cFEMemCard_checkNextAvailableDevice(this, mp, mp->mSelectedDevice, 1)
            == cFEMemCard::kNoNextDevice)
            getObj_ECA0(this, str_arrw_left_b)->setVisible(0);
        else
            getObj_ECA0(this, str_arrw_left_b)->setVisible(1);
        if (cFEMemCard_checkNextAvailableDevice(this, mp, mp->mSelectedDevice, 0)
            == cFEMemCard::kNoNextDevice)
            getObj_ECA0(this, str_arrw_right_b)->setVisible(0);
        else
            getObj_ECA0(this, str_arrw_right_b)->setVisible(1);
    }
    if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
        sprintf(name, str_pct_dmemory_card_b, 1);
        cUIText* widget = getObj_ECA0(this, name);
        widget->setUseStaticColour(0);
        widget->setStatic(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_hideActionButtons);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_ps2x_b[];
extern char str_x_save[];
extern char str_o_delete[];
extern char str_ps2sq_b[];

/**
 * Hides or shows all four action buttons of the save-records overlay.
 *
 * Only acts when @p on differs from +0x22C (On Tour mIsHidden): sets "ps2x_b", "x_save", "o_delete" and "ps2sq_b"
 * visible when @p on is false and hidden when true, then stores @p on at +0x22C.
 *
 * @param on  true to hide the buttons
 */
void cOVState_SAVEOPTIONS::hideActionButtons(bool on)
{
    if (mIsHidden != on) {
        int off = !on;
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2x_b))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_x_save))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_o_delete))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2sq_b))->setVisible(off);
        mIsHidden = on;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_hideDeleteButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_o_delete[];
extern char str_ps2sq_b[];

/**
 * Hides or shows the save-records overlay's delete button.
 *
 * Sets "o_delete" and "ps2sq_b" visible when @p on is false and hidden when true, and stores !@p on at +0x220 (On Tour
 * mDeleteButtonActive).
 *
 * @param on  true to hide the button
 */
void cOVState_SAVEOPTIONS::hideDeleteButton(bool on)
{
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_o_delete))->setVisible(!on);
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2sq_b))->setVisible(!on);
    mDeleteButtonActive = !on;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_hideMainButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_ps2x_b[];
extern char str_x_save[];

/**
 * Hides or shows the save-records overlay's save button.
 *
 * Sets "ps2x_b" and "x_save" visible when @p on is false and hidden when true, and stores !@p on at +0x224 (On Tour
 * mMainButtonActive). @p loadBlocked is ignored.
 *
 * @param loadBlocked  whether the load button should be hidden (unused: the screen has no load button)
 * @param on  true to hide the save button
 */
void cOVState_SAVEOPTIONS::hideMainButton(bool loadBlocked, bool on)
{
    cUIThing* xButton = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2x_b));
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_x_save))->setVisible(!on);
    mMainButtonActive = !on;
    xButton->setVisible(!on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_SAVEOPTIONS_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cSSXApp_getMCManager(void* self);
extern "C" void cMCOverlayManager_writeSetFileType(void* self, int a, int b);
// PORT: the unit declares cMCOverlayManager_SetAction as returning void*; this caller ignores the result (void view by
// asm label).
extern "C" void cMCOverlayManager_SetAction_v(void* self, int mode) __asm__("cMCOverlayManager_SetAction");

/**
 * Handles the save-records overlay's file-slot buttons: save the settings, back out, or ask to delete a save.
 *
 * Same as cOVState_SAVEREPLAY_onWidgetEvent without the replay buffer. Ignores events without a widget or while busy (+0x1A8,
 * mIsProcessing). kONNEXT (select), when mState (+0x1C0) is not kDONE and the display state (+0x214) is kDISPLAY_ON:
 * stores the
 * widget's slot (miMiscData) in +0x1C4 (mSlot) and the manager's mFileCursor, starts the save with
 * cMCOverlayManager_writeSetFileType(manager, 2, -1) (On Tour writeSetFileType, file type 2 = settings) and sets mIsProcessing,
 * mIsSavePressed (+0x1DC) and mState 3 (kSAVING). kONPREV (back) sets mIsCancelPressed (+0x1E4), resets the manager
 * to state 0 (vtable slot 1, cMCOverlayManager_SetState) when mState is kSTART, kCHECKING or kSKIP, and sets mState
 * kDONE. kONOPTION, on a usable device (mpMemCard slot 54) in mState kCHECKING for a slot holding a save
 * (cPS2MemCard_HasFileName): mIsProcessing, mState kDELETING,
 * cMCOverlayManager_SetAction(0) and manager state 0x18 (On Tour kMCOverlay_DeleteConfirm).
 *
 * @param msg  the widget the event is for (its mMiscData is the file slot)
 * @param type  the widget event: kONNEXT select, kONPREV back, kONOPTION delete
 */
void cOVState_SAVEOPTIONS::onWidgetEvent(cUIThing* msg, unsigned int type)
{
    if (msg == 0)
        return;
    if (mIsProcessing != 0)
        return;
    switch (type)
    {
    case cUIState::kONNEXT:
    {
        int one = 1;
        if (mState == cFEMemCard::kDONE)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        int st = mScreenStatus;
        if (st != cFEMemCard::kDISPLAY_ON)
            return;
        int fileSlot = msg->mMiscData;
        mSlot = fileSlot;
        mp->mFileCursor = fileSlot;
        mIsProcessing = one;
        cMCOverlayManager_writeSetFileType(mp, 2, -1);
        mIsSavePressed = one;
        mIsProcessing = one;
        mState = st;
        break;
    }
    case cUIState::kONPREV:
    {
        cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        if (mIsProcessing == true)
            return;
        int cardState = mState;
        if (cardState == cFEMemCard::kDONE)
            return;
        mIsCancelPressed = 1;
        if (cardState == cFEMemCard::kSTART || cardState == cFEMemCard::kSKIP || cardState == cFEMemCard::kCHECKING)
            mp->SetState(0);
        mState = cFEMemCard::kDONE;
        break;
    }
    case cUIState::kONOPTION:
    {
        int one = 1;
        if (mState == cFEMemCard::kDONE)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        if (!mp->mpMemCard->IsActionable(mp->mSelectedDevice))
            return;
        int fileSlot = msg->mMiscData;
        mSlot = fileSlot;
        mp->mFileCursor = fileSlot;
        int cardState = mState;
        if (cardState != one)
            return;
        if (!mp->mpMemCard->HasFileName(mSlot))
            return;
        mIsProcessing = cardState;
        mState = cFEMemCard::kDELETING;
        cMCOverlayManager_SetAction_v(mp, 0);
        mp->SetState(0x18);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern "C" void cUIState_hideObjSafe(void* self, char* name);
extern char str_62reward_list[];
extern char str_OV_darkblue[];
extern char str_Menu0000_b[];
extern char str_up[];
extern char str_down[];

/**
 * Builds the rewards list overlay ("62reward_list" over "OV_darkblue") and sizes its menu to the rewards.
 *
 * Zeroes the reward count (mItemSize) and runs cOVState_REWARDS_checkRewardList(this, 0, -1), which probably counts
 * them into it. "Menu0000" loses its wrap flag (mAttr bit 0x80) and becomes scrollable when it has fewer rows than
 * rewards, else gets mDisableDirSound; the "up" / "down" arrows start hidden.
 */
void cOVState_REWARDS::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_62reward_list), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    void* engine2 = mpEngine;
    void* bg = cUIEngine_addScreenByHashName(engine2, this, GetHashValue32(str_OV_darkblue), 0);
    if (bg != 0) {
        cUIScreen_playFrame(bg, 0, 0);
    }
    cOVState_onCreateScreen(this);
    mItemSize = 0;
    checkRewardList(0, -1);
    cUIMenu* menu = (cUIMenu*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Menu0000_b));
    if (menu != 0) {
        menu->mAttr.mWrap = false;
        if (menu->mScrollItemNum < mItemSize) {
            cUIMenu_setScrollableMenu(menu, mItemSize);
        } else {
            // mDisableDirSound (bit 3), set with a word read-modify-write as retail does
            *(int*)&menu->mAttrMenu |= 8;
        }
    }
    cUIState_hideObjSafe(this, str_up);
    cUIState_hideObjSafe(this, str_down);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cUIState_onGainFocus(void* self);
extern "C" void cOVState_REWARDS_updateMenu(cOVState_REWARDS* self, int a1);

/**
 * Runs the base UI-state focus handling, then refreshes the rewards menu.
 *
 * Calls cUIState_onGainFocus() and then cOVState_REWARDS_updateMenu(this, 0).
 */
void cOVState_REWARDS::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
    updateMenu(0);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_onWidgetEvent);
#ifdef SKIP_ASM
extern int cOVStateManager_mStatus;
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBERewardInterface_clearUserAwards(void* iface);

/**
 * On Cross, clears the player's new-award list and lets the overlay manager move on.
 *
 * Sets the pending overlay action cOVStateManager_mStatus to 1 (cOVStateManager_update then calls cOVStateManager_gotoNextOverlay, which probably
 * triggers the next end-of-event overlay) and calls cBERewardInterface_clearUserAwards() on the reward
 * interface (0xD).
 *
 * @param pWidget  the item; ignored when null
 * @param key  the widget event; only kONNEXT (Cross) acts
 */
void cOVState_REWARDS::onWidgetEvent(cUIThing* pWidget, unsigned int key)
{
    if (pWidget != 0) {
        if (key == cUIState::kONNEXT) {
            cOVStateManager_mStatus = 1;
            cBERewardInterface_clearUserAwards(cBE_getInterface_Fv(cBE_getBE(), 13));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_onWidgetMenu);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cOVState_REWARDS_updateMenu(cOVState_REWARDS* self, int a);

/**
 * Handles the rewards menu's notifications: refills the rows on a scroll and picks the button feedback.
 *
 * kSCROLLUPDATE (scroll offset changed) refills the rows from @p index (cOVState_REWARDS_updateMenu). Triangle,
 * Square and Circle (kONPREVIOUS, kONOPTION, kONMISC) give 0; kSCROLLUP / kSCROLLDOWN give 0 with fewer than 10
 * rewards (+0x9C).
 *
 * @param id  the menu (On Tour pMenu); unused
 * @param event  the menu event (tUIMenuEvent: kSCROLLUP / kSCROLLDOWN scrolled, kSCROLLUPDATE offset changed,
 *               kSCROLLCHANGE selection changed, kONNEXT .. kONMISC buttons)
 * @param index  the new scroll offset for kSCROLLUP .. kSCROLLCHANGE
 * @return 1 for kSCROLLUPDATE, 0 as above, else 0x101 (animation and sound)
 */
int cOVState_REWARDS::onWidgetMenu(cUIMenu* id, unsigned int event, unsigned int index)
{
    switch (event) {
    case cUIMenu::kSCROLLUPDATE:
        updateMenu(index);
        return 1;
    case cUIMenu::kONPREVIOUS: case cUIMenu::kONOPTION: case cUIMenu::kONMISC:
        return 0;
    case cUIMenu::kSCROLLUP: case cUIMenu::kSCROLLDOWN:
        if (mItemSize < 10) {
            return 0;
        }
        /* fall through */
    case cUIMenu::kSCROLLCHANGE: case cUIMenu::kONNEXT:
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_checkRewardList);
#ifdef SKIP_ASM
#include "be/beintreward.h"
#include "be/beuserawards.h"
#include "be/berewarddb.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
int cBELibrary_getRiderIndex(int i);
int cBELibrary_getCharacterID(int i);
extern "C" void* cBEBoltInterface_getBoltDB_F7B8() __asm__("cBEBoltInterface_getBoltDB__FPv");
extern "C" unsigned short* getDollarString(int cash);
extern "C" void strcpy1(unsigned short* dst, unsigned short* src);
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
extern "C" void usprintf(unsigned short* dst, const char* fmt, ...);
// The unit declares sprintf2 with a UTF-16 format; it takes an ASCII one ([O] sprintf(unsigned short*, const char*)).
extern void sprintf2_F7B8(unsigned short* dst, const char* fmt, ...) __asm__("sprintf2");
extern "C" void* memset(void* p, int c, int n);
extern char str_empty_e[];
extern char* D_00441CE8[];  // the award types' heading string names, by type
extern char* D_00441C68[];  // the 32 award categories' string names

// The localized string of a string name (SSXApp->FELocale's getStringByHash, slot 4).
#if RETAIL_VTABLES
struct sVE_F7B8 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};
// NOTE: a macro, not an inline function: retail evaluates the name after it has loaded the locale and its slot.
#define LOCALIZE_F7B8(name)                                                \
    ({                                                                     \
        cFELocale* locale = SSXApp->FELocale;                              \
        sVE_F7B8* vt = (sVE_F7B8*)VPTR_OF(cUILocaleInterface, locale);     \
        void* self = vthis(locale, vt[4]);                                 \
        vt[4].fn(self, GetHashValue32(name));                              \
    })
#else
#define LOCALIZE_F7B8(name) SSXApp->FELocale->getStringByHash(GetHashValue32(name))
#endif /* RETAIL_VTABLES */

/**
 * Writes one row of the reward list into @p pText, or counts the rows.
 *
 * The rows, in order: the cash of the last event ("kT_CMNCashEarnedNum"), then for each of the 32 award categories
 * that gave something a heading and its awards: by type 0-7 the set bits of the award's mask (a type heading and the
 * reward's name; type 2, the peak passes, only the name), type 8 the cheat character, type 9 the bolt the character
 * got (board graphic or accessory, bolt flag 0x800). Categories 17-19 are headed "kT_REWPlatEarned" after a platinum
 * medal (mLastEventMedal 0).
 *
 * @param pText  receives the row's text (empty past the last row); not used when counting
 * @param index  the row, or -1 to store the number of rows in mItemSize
 */
void cOVState_REWARDS::checkRewardList(unsigned short* pText, int index)
{
    cBERewardInterface* rewards = (cBERewardInterface*)cBE_getInterface_Fv(cBE_getBE(), 0xD);
    cBEUserAwards* awards = (cBEUserAwards*)rewards->getUserAwards();
    cBERewardDB* rewardDB = cBERewardInterface::getDB();
    int heading = 0;        // the row of the current category's heading
    int row = 0;
    int wanted = index + 1;
    int bitIndex[10];
    unsigned short text[100];
    unsigned short name[100];
    unsigned short format[100];
#ifdef HOST
    int cash = rewards->mLastEventCashReward, hostMedal = rewards->mLastEventMedal, rider = 0;
    PC_HOOK(career_rewards_list, (void**)&awards, &cash, &hostMedal, &rider); // PC: an online career (pc/ctm)
#else
#define cash rewards->mLastEventCashReward
#define rider 0
#endif /* HOST */
    if (awards->getTotalNumAwards() != 0 || cash != 0) {
        memset(bitIndex, 0, sizeof(bitIndex));
        if (cash != 0) {
            row++;
            heading++;
            if (wanted == row) {
                strcpy1(text, LOCALIZE_F7B8("kT_CMNCashEarnedNum"));
                sprintf1(pText, text, getDollarString(cash));
                return;
            }
        }
        for (int category = 0; category < 32; category++) {
            row++;
            heading++;
            for (int type = 0; type < 10; type++) {
                int nAwards = awards->getNumAwards(category, type);
                if (type == 8) {
                    if (nAwards >= 10) {    // a cheat character's id
                        row++;
                        if (wanted == row) {
                            strcpy1(text, LOCALIZE_F7B8(D_00441CE8[type]));
                            sprintf1(name, text, rewardDB->getRewardName(type, nAwards - 10));
                            sprintf2_F7B8(pText, "      %s", name);
                            return;
                        }
                    }
                } else if (type == 9) {
                    if (nAwards > 0) {
                        row++;
                        if (wanted == row) {
                            int characterId = cBELibrary_getCharacterID(cBELibrary_getRiderIndex(rider));
                            int boltId = awards->mAwards.iCharBoltID;
                            cBEBoltDB* boltDB = (cBEBoltDB*)cBEBoltInterface_getBoltDB_F7B8();
                            int boltIndex = boltDB->findBoltIndex(characterId, boltId);
                            tBEBoltDef* bolt;
                            if (boltIndex < 0) {
                                bolt = 0;
                            } else {
                                bolt = &boltDB->mpCharBolts[boltIndex];
                            }
                            if (bolt->flags & 0x800) {
                                strcpy1(format, LOCALIZE_F7B8("kT_REWBoardGraphic"));
                            } else {
                                strcpy1(format, LOCALIZE_F7B8("kT_REWAccessory"));
                            }
                            usprintf(text, "      %s", format);
                            sprintf1(pText, text, bolt->name);
                            return;
                        }
                    }
                } else if (nAwards > 0) {
                    unsigned char* pBits = (unsigned char*)awards->getAwardBits(type);
                    while (nAwards > 0) {
                        if (awards->isBitSet(bitIndex[type], pBits)) {
                            nAwards--;
                            row++;
                            if (wanted == row) {
                                if (type != 2) {
                                    strcpy1(name, LOCALIZE_F7B8(D_00441CE8[type]));
                                    usprintf(text, "      %s", name);
                                    sprintf1(pText, text, rewardDB->getRewardName(type, bitIndex[type]));
                                } else {
                                    sprintf2_F7B8(pText, "      %s",
                                                  LOCALIZE_F7B8((char*)rewardDB->getRewardName(type, bitIndex[type])));
                                }
                                return;
                            }
                        }
                        bitIndex[type]++;
                    }
                }
            }
            if (heading != row) {
                if (heading == wanted) {
                    const char* kpFormatStr = "%s";
                    int medal = -1;
#ifdef HOST
                    medal = hostMedal;
#else
                    cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE_getInterface_Fv(cBE_getBE(), 0xD);
                    if (pRewardInt) {
                        medal = pRewardInt->mLastEventMedal;
                    }
#endif /* HOST */
                    if ((unsigned)(category - 17) < 3 && medal == 0) {
                        sprintf2_F7B8(pText, kpFormatStr, LOCALIZE_F7B8("kT_REWPlatEarned"));
                        return;
                    }
                    sprintf2_F7B8(pText, kpFormatStr, LOCALIZE_F7B8(D_00441C68[category]));
                    return;
                }
                heading = row;
            } else {
                heading--;
                row = heading;
            }
        }
    }
    if (index == -1) {
        mItemSize = heading;
    } else {
        sprintf2_F7B8(pText, str_empty_e);
    }
#ifndef HOST
#undef cash
#undef rider
#endif /* HOST */
}
#undef LOCALIZE_F7B8
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_updateMenu);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct sName_1FFD08 {
    char c[2];
};
extern char str_0_b[];

/**
 * Fills the nine visible reward rows starting at reward @p base and shows the scroll arrows that apply.
 *
 * Rows "0".."8" get the text of reward base + i (cOVState_REWARDS_checkRewardList). With fewer than 10
 * rewards (mItemSize) every row is drawn in a fixed static colour (mStaticColour, slot 25) and made static (slot 8),
 * without a null check on the row. "up" is shown when @p base is not 0, "down" while rewards remain past base
 * + 9.
 *
 * @param base  index of the reward in the top row (On Tour offset)
 */
void cOVState_REWARDS::updateMenu(int base)
{
    sName_1FFD08 name = *(sName_1FFD08*)str_0_b;
    unsigned short text[200];
    int i;
    for (i = 0; i < 9; i++) {
        name.c[0] = '0' + i;
        checkRewardList(text, i + base);
        cUIText* textObj = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name.c));
        if (textObj != 0) {
            cUIText_setUnicodeString(textObj, text);
        }
        if (mItemSize < 10) {
            tARGB color;
            color.A = 1.0f;
            color.R = 0.3960784673690796f;
            color.G = 0.7215686440467834f;
            color.B = 0.7882353663444519f;
            textObj->mStaticColour = color;
            textObj->setUseStaticColour(1);
            textObj->setStatic(1);
        }
    }
    if (base == 0) {
        cUIText* textObj = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_up));
        if (textObj != 0) {
            textObj->setVisible(0);
        }
    } else {
        cUIText* textObj = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_up));
        if (textObj != 0) {
            textObj->setVisible(1);
        }
    }
    if (mItemSize <= base + 9) {
        cUIText* textObj = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_down));
        if (textObj != 0) {
            textObj->setVisible(0);
        }
    } else {
        cUIText* textObj = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_down));
        if (textObj != 0) {
            textObj->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepause", cOVState_REWARDS_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int idx);
extern "C" char* cBECharacterInterface_getShortName(void* iface, int id);
extern "C" unsigned short* getPeakChallengeEventName(int id);
extern "C" void strcpy1(unsigned short* dst, unsigned short* src);
extern "C" void strcpy3(unsigned short* dst, char* src);
extern "C" void sprintf2(unsigned short* buf, unsigned short* fmt, ...);
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, unsigned short* s);
extern char str_pct_S_Jam[];
extern char str_pct_S_pct_s[];
extern char str_title_rewardlisting[];
extern char str_1text[];
extern unsigned short str_pct_S_b[];
extern char str_kT_OVRCMNCongratUser[];
extern char str_kT_cmnSlopeCaps[];
extern char str_kT_cmnBigAirCaps[];
extern char str_kT_cmnPipeCaps[];
extern char str_kT_cmnRaceCaps_b[];

struct sVE_1FFF78 { short delta; short index; unsigned short* (*fn)(void*, int); };

static inline unsigned short* lookupString_1FFF78(char* name)
{
    cFELocale* g = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVE_1FFF78* vt = (sVE_1FFF78*)VPTR_OF(cUILocaleInterface, g);
    void* t = vthis(g, vt[4]);
    return vt[4].fn(t, GetHashValue32(name));
#else
    return g->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

/**
 * Fills in the rewards overlay's event title and congratulation text the first time it is shown.
 *
 * Runs while mDoneTransition (+0x48) is 0, then sets it. "title_rewardlisting" names the event: the peak
 * event title (getPeakChallengeEventName) for the peak events (cGameEvent kGAMEEVENT_TIME_PEAK1 .. kGAMEEVENT_POINTS_PEAK3), "%S -
 * Jam" for kGAMEEVENT_RIVALPOINTS, else "%S - %s" with the location name and the mode label (cGameMode
 * kGAMEMODE_RACE / kGAMEMODE_TIMECHALLENGE race, then slopestyle, big air, pipe). "1text" gets
 * kT_OVRCMNCongratUser with the human rider's short name.
 *
 * @return always 0
 */
// Rewards overlay: fills in the event-result and reward texts the first time it is shown.
bool cOVState_REWARDS::onGainTransition(int)
{
    if (mDoneTransition == 0) {
        unsigned short result[104];
        unsigned short fmt[0x10];
        unsigned short reward[104];
        unsigned short name[0x20];
        void* board = cBE_getInterface_Fv(cBE_getBE(), 2);
        void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
        void* race = cBE_getInterface_Fv(cBE_getBE(), 0);
        int mode = cBENewRaceInterface_newRace.cGameMode;
        int kind = cBENewRaceInterface_newRace.cGameEvent;
        switch (kind) {
        case kGAMEEVENT_TIME_PEAK1 ... kGAMEEVENT_POINTS_PEAK3:
            strcpy1(result, getPeakChallengeEventName(kind));
            break;
        case kGAMEEVENT_RIVALPOINTS:
            strcpy3(fmt, str_pct_S_Jam);
            sprintf1(result, fmt, cBENewRaceInterface_getLocationName1(race));
            break;
        default: {
            unsigned short* label = 0;
            switch (mode) {
            case kGAMEMODE_RACE:
            case kGAMEMODE_TIMECHALLENGE:
                label = lookupString_1FFF78(str_kT_cmnRaceCaps_b);
                break;
            case kGAMEMODE_SLOPESTYLE:
                label = lookupString_1FFF78(str_kT_cmnSlopeCaps);
                break;
            case kGAMEMODE_BIGAIR:
                label = lookupString_1FFF78(str_kT_cmnBigAirCaps);
                break;
            case kGAMEMODE_HALFPIPE:
                label = lookupString_1FFF78(str_kT_cmnPipeCaps);
                break;
            }
            strcpy3(fmt, str_pct_S_pct_s);
            sprintf1(result, fmt, cBENewRaceInterface_getLocationName1(race), label);
            break;
        }
        }
        cUIText_setUnicodeString(cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_title_rewardlisting)),
                result);
        int id = cBENewPlayerInterface_getHumanRider(player, 0);
        void* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_1text));
        sprintf2(name, str_pct_S_b, cBECharacterInterface_getShortName(board, id));
        unsigned short* text = lookupString_1FFF78(str_kT_OVRCMNCongratUser);
        sprintf1(reward, text, name);
        cUIText_setUnicodeString(obj, reward);
    }
    mDoneTransition = 1;
    return false;
}
#endif

