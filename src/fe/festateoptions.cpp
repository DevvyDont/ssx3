#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "fe/fepopupoptionreset.h"
#include "fe/fepopupscreenpos.h"
#include "input/padcache.h"
#include "input/ps2pad.h"
#include "fe/fepopupconfirm.h"
#include "pc_hook.h"
#include "ui/uitext.h"
#include "fe/fepopupvideocalibration.h"
#include "ui/uilistbox.h"
#include "ui/uislider.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ferider.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/fecustom.h"
#include "fe/festateprofile.h"
#include "fe/festateoptions.h"
#include "ui/uimenu.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "fe/festateoptionssound.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionsgame.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "fe/festatenet.h"
#include "sound/soundsys.h"
#include "ui/uiscreen.h"
#if !RETAIL_VTABLES
// Host build: the classes constructed and placement new (for objects whose memory is allocated ahead) for the
// new-expressions below; the PS2 build calls the constructors by their C names.
#include "fe/keyboardpopup.h"
#include "placementnew.h"
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_18options[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);

/**
 * Creates the options menu screen ("18options") and shows its first frame.
 *
 * Then clears the word at +0x48 and sets the word at +0x4C to 1 (onPopupEvent writes the same pair after the
 * save-options prompt).
 */
void cFEStateOptions::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_18options), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    mbToSaveOptionScreen = 0;
    mbLetFrameGo = 1;
    PC_HOOK(options_screen, this);          // PC: entry "1" becomes Graphics Options, HUD Options leaves (pc/options.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_1_c[];
extern char str_2[];
extern char str_3[];
extern char str_4[];
extern char str_5[];
extern char str_6[];
extern char str_7[];
extern char str_8[];

static inline int Is_00188870(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Tags each options menu entry ("1" to "8") with the id of the state it opens.
 *
 * Stores the id in the widget's misc data (+0x18): 0x1C, 0x1D, 0x1F, 0x1E, 0x20, 0x24, 0x24 and 0x22;
 * onWidgetEvent passes it to the custom interface to get the next state.
 *
 * @param item  the widget being created; matched by its hash name (+0x38)
 */
void cFEStateOptions::onWidgetCreate(cUIThing* item)
{
    if (Is_00188870(item->mHashName, str_1_c)) {
        item->mMiscData = 0x1C;
    } else if (Is_00188870(item->mHashName, str_2)) {
        item->mMiscData = 29;
    } else if (Is_00188870(item->mHashName, str_3)) {
        item->mMiscData = 0x1F;
    } else if (Is_00188870(item->mHashName, str_4)) {
        item->mMiscData = 0x1E;
    } else if (Is_00188870(item->mHashName, str_5)) {
        item->mMiscData = 0x20;
    } else if (Is_00188870(item->mHashName, str_6)) {
        item->mMiscData = 36;
    } else if (Is_00188870(item->mHashName, str_7)) {
        item->mMiscData = 36;
    } else if (Is_00188870(item->mHashName, str_8)) {
        item->mMiscData = 34;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIScreen;
int cUIScreen_getFrameByLabel(cUIScreen* self, int label) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cKeyboardPopup_cKeyboardPopup(void* self, void* engine, void* owner, int a3, int a4);
extern "C" void cKeyboardPopup_setInputText(void* self, char* s);
extern "C" void cKeyboardPopup_setStatic2(void* self, char* s);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int a1, int a2, int a3);
extern "C" bool applyCheatCode(void* self);
extern "C" void cFEStateOptions_saveOptionPrompt(cFEStateOptions* self);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cUIStateStack_push(void* list, void* item);
extern char str_cKeyboardPopup[];
extern char str_TransitionOut[];
extern char str_empty_d[];
extern char str_6[];
extern char str_8[];
extern int cFEStateOptions_gameChangedFlag;
extern int cFEStateOptions_soundChangedFlag;
extern int cFEStateOptions_hudChangedFlag;
extern int cFEStateOptions_controllerChangedFlag;
extern int cFEStateOptions_savePromptShownFlag;
extern cUISoundInterface gUISoundNull;


static inline int Is_00188980(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Handles a widget event on the options menu (select, back, keyboard popup closed).
 *
 * kONNEXT (select): entry "6" opens a cKeyboardPopup with empty text; entry "8" asks to save first
 * (cFEStateOptions_saveOptionPrompt, probably saveOptionPrompt) when an options-changed flag (cFEStateOptions_gameChangedFlag/D4/D8/DC) is set and
 * cFEStateOptions_savePromptShownFlag is clear, otherwise it sets the pending-delete bit 0x80 of mAttrState (+0x1C), plays
 * "TransitionOut" and, when +0x48 is set, stores 0x18 at +0xC of the custom interface; every other entry (and
 * "8" with +0x48 set) pushes the state that the engine's custom interface (engine + 0x0) virtual slot 4,
 * probably getNextState returns for the widget's misc data.
 *
 * kONPREV (back) does the same save check or transition-out. kONKEYBOARDEND (the keyboard popup is done) checks the
 * typed text with applyCheatCode (unknown) and plays sound 6 on a result of 1, else 4, through the engine's sound
 * interface (gUISoundNull by default), then forgets the popup.
 *
 * @param widget  the widget the event is for
 * @param event  UI event code (kONNEXT, kONPREV or kONKEYBOARDEND are handled)
 */
void cFEStateOptions::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    switch (event) {
    case cUIState::kONNEXT:
        if (PC_HOOK_HANDLED(options_select, this, widget))
            break;                          // PC: entry "1" opens Graphics Options (pc/options.cpp)
        if (Is_00188980(widget->mHashName, str_6)) {
            void* mem = cMemMan_alloc(1092, str_cKeyboardPopup, 0x100, 0);
#if RETAIL_VTABLES
            void* pop = cKeyboardPopup_cKeyboardPopup(mem, (char*)mpEngine, (this), 0, mCtrlBits);
#else
            void* pop = new (mem) cKeyboardPopup(mpEngine, this, 0, mCtrlBits);
#endif /* RETAIL_VTABLES */
            mpKeyboard = (cKeyboardPopup*)pop;
            cKeyboardPopup_setInputText(pop, str_empty_d);
            cKeyboardPopup_setStatic2(mpKeyboard, str_empty_d);
            cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
            cUIStateStack_pushPopup(&mpEngine->mStateStack, mpKeyboard);
            break;
        } else if (Is_00188980(widget->mHashName, str_8)) {
            if (cFEStateOptions_savePromptShownFlag == 0 && (cFEStateOptions_gameChangedFlag != 0 || cFEStateOptions_soundChangedFlag != 0 || cFEStateOptions_controllerChangedFlag != 0 || cFEStateOptions_hudChangedFlag != 0)) {
                saveOptionPrompt();
                break;
            }
            cFEStateOptions_savePromptShownFlag = 0;
            mAttrState |= 0x80;
            int frame = cUIScreen_getFrameByLabel(mpScreen, GetHashValue32(str_TransitionOut));
            if (frame != cUIScreen::kNoFrame)
                cUIScreen_playFrame(mpScreen, frame, 1);
            if (mbToSaveOptionScreen == 0)
                break;
            cFECustom* custom = (cFECustom*)mpEngine->mpCustom;
            if (custom != 0)
                custom->mProfileLaunchScreen = 24;
        }
        {
            cUICustomInterface* custom = mpEngine->mpCustom;
            cUIState* r = custom->getNextState(this, widget->mMiscData);
            if (r != 0)
                cUIStateStack_push(&mpEngine->mStateStack, r);
        }
        break;
    case cUIState::kONPREV: {
        if (cFEStateOptions_savePromptShownFlag == 0 && (cFEStateOptions_gameChangedFlag != 0 || cFEStateOptions_soundChangedFlag != 0 || cFEStateOptions_controllerChangedFlag != 0 || cFEStateOptions_hudChangedFlag != 0)) {
            saveOptionPrompt();
            break;
        }
        cFEStateOptions_savePromptShownFlag = 0;
        mAttrState |= 0x80;
        int frame = cUIScreen_getFrameByLabel(mpScreen, GetHashValue32(str_TransitionOut));
        if (frame != cUIScreen::kNoFrame)
            cUIScreen_playFrame(mpScreen, frame, 1);
        break;
    }
    case cUIState::kONKEYBOARDEND: {
        int r = applyCheatCode((char*)mpKeyboard + 0x74);
        cUISoundInterface* obj = &gUISoundNull;
        cUISoundInterface* sound = mpEngine->mpSound;
        if (sound != 0)
            obj = sound;
        if (obj != 0) {
            if (r == true) {
                obj->playSound(6);
            } else {
                obj->playSound(4);
            }
        }
        mpKeyboard = 0;
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_onInputBegin);
#ifdef SKIP_ASM
extern int gReplayPadNum;

/**
 * Records which controller started input on the options menu.
 *
 * Stores the input's byte at +4 (probably the controller port) in gReplayPadNum.
 *
 * @param pInput  the UI input object
 * @return always 0
 */
bool cFEStateOptions::onInputBegin(cUIInput* pInput)
{
    gReplayPadNum = pInput->mPadNum;
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_onWidgetMenu);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cList_getByIndex(void* list, int index);
extern char str_8[];

/**
 * Filters menu keys on the options menu.
 *
 * kONOPTION and kONMISC give 0x100. kONNEXT on the entry hashed "8", or kONPREVIOUS anywhere, gives 1 when the word at
 * +0x4C is 0 and 0x101 otherwise; every other key gives 0x101.
 *
 * @param menu  the menu; its entry list is at +0x74
 * @param key  menu key/event code
 * @param index  index of the current entry in the menu list
 * @return 0x100, 0x101 or 1 (menu handling codes)
 */
int cFEStateOptions::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int index)
{
    if (key < 10) {
        if (key >= 8) {
            return 0x100;
        }
    }
    if (key == cUIMenu::kONNEXT) {
        int itemHash = ((cUIThing*)cList_getByIndex((char*)&menu->mList, index))->mHashName;
        if (itemHash == GetHashValue32(str_8)) {
            goto check;
        }
    }
    if (key == cUIMenu::kONPREVIOUS) {
    check:
        int result = 257;
        if (mbLetFrameGo == 0) {
            result = 1;
        }
        return result;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_onPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
struct cUIText;
extern char str_reset_text[];
extern char str_kT_FESaveOptionsQuesPS2[];
extern char str_111resetopts[];
extern char str_8[];


static inline int IsK188D08(int id, char* s)
{
    return id == GetHashValue32(s);
}

/**
 * Handles events from the save-options popup.
 *
 * kONPOPUPCREATE sets the popup screen's "reset text" to kT_FESaveOptionsQuesPS2. kONPOPUPDESTROY from the popup
 * hashed "111resetopts" reads the answer (popup virtual slot 23), stores it at +0x48, sets +0x4C to 1 and
 * re-sends entry "8" to this state's virtual slot 19 (probably onWidgetEvent) as kONNEXT (yes) or kONPREV (no).
 *
 * @param popup  the popup state; its hash (+0xC) and screen (+0x40) are read
 * @param event  popup event code (kONPOPUPCREATE or kONPOPUPDESTROY are handled)
 */
void cFEStateOptions::onPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case cUIState::kONPOPUPCREATE: {
        void* scr = popup->mpScreen;
        cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(scr, GetHashValue32(str_reset_text));
        if (text != 0) {
            text->setUnicodeStringByID(GetHashValue32(str_kT_FESaveOptionsQuesPS2));
        }
        break;
    }
    case cUIState::kONPOPUPDESTROY:
        if (IsK188D08(popup->mHashName, str_111resetopts)) {
            void* uiObj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_8));
            if ((int)popup->getData(0)) {
                if (uiObj != 0) {
                    mbToSaveOptionScreen = 1;
                    mbLetFrameGo = 1;
                    onWidgetEvent((cUIThing*)uiObj, 5);
                }
            } else {
                if (uiObj != 0) {
                    mbToSaveOptionScreen = 0;
                    mbLetFrameGo = 1;
                    onWidgetEvent((cUIThing*)uiObj, 6);
                }
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptions_saveOptionPrompt);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cUIState_cUIState1(void* self, void* engine, void* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEPopupOptionReset[];
extern void* cFEPopupOptionReset_vtbl[];
extern int cFEStateOptions_gameChangedFlag;
extern int cFEStateOptions_soundChangedFlag;
extern int cFEStateOptions_hudChangedFlag;
extern int cFEStateOptions_controllerChangedFlag;
extern int cFEStateOptions_savePromptShownFlag;

/**
 * Pushes the save-options popup (a cFEPopupOptionReset) over the options menu and clears every options-changed flag.
 *
 * Allocates the 76-byte popup (tag "cFEPopupOptionReset"), constructs it as a child of this state (cUIState_cUIState1 with
 * the engine at +0x10), stores its vtable cFEPopupOptionReset_vtbl, clears its byte at +0x48 and pushes it onto the engine's state
 * stack (engine + 0x18) with cUIStateStack_pushPopup. cFEStateOptions_onPopupEvent sets the popup's question to
 * kT_FESaveOptionsQuesPS2 and handles the answer.
 *
 * It then clears the game, sound, HUD and controller changed flags (cFEStateOptions_gameChangedFlag, cFEStateOptions_soundChangedFlag, cFEStateOptions_hudChangedFlag, cFEStateOptions_controllerChangedFlag),
 * sets cFEStateOptions_savePromptShownFlag to 1 (cFEStateOptions_onWidgetEvent only prompts while it is 0 and clears it when the menu is left)
 * and clears +0x4C, which cFEStateOptions_onPopupEvent sets to 1 once the popup is answered.
 */
void cFEStateOptions::saveOptionPrompt()
{
#if RETAIL_VTABLES
    cFEPopupOptionReset* savePopup = (cFEPopupOptionReset*)((char*)operator new(76, str_cFEPopupOptionReset, 0x100, 0));
    cUIState_cUIState1(savePopup, mpEngine, this);
    VPTR_OF(cListNode, savePopup) = cFEPopupOptionReset_vtbl;
    savePopup->mAccept = 0;
#else
    cFEPopupOptionReset* savePopup = new (str_cFEPopupOptionReset, 0x100, 0) cFEPopupOptionReset(mpEngine, this);
#endif /* RETAIL_VTABLES */
    cUIStateStack_pushPopup(&mpEngine->mStateStack, savePopup);
    cFEStateOptions_hudChangedFlag = 0;
    cFEStateOptions_savePromptShownFlag = 1;
    cFEStateOptions_controllerChangedFlag = 0;
    cFEStateOptions_soundChangedFlag = 0;
    cFEStateOptions_gameChangedFlag = 0;
    mbLetFrameGo = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_cFEStateOptionsGame1);
#ifdef SKIP_ASM
/**
 * Constructs the game options state (tag "cFEStateOptionsGame", 76 bytes), which cFECustom_getNextState creates for
 * state 28.
 *
 * Runs cUIState's constructor cUIState_cUIState with @p engine, stores cFEStateOptionsGame_vtbl in mVtbl (+0x8) and
 * sets mHashName (+0xC) to 0x1C. Unlike the sound, HUD and controller constructors it leaves its changed flag
 * cFEStateOptions_gameChangedFlag alone. cFEStateOptionsGame_cFEStateOptionsGame is the variant built with a null
 * engine.
 *
 * @param engine  the UI engine
 */
cFEStateOptionsGame::cFEStateOptionsGame(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 0x1C;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" int cUIListBox_addEntryByStringID_i(void* box, int id, int idx) __asm__("cUIListBox_addEntryByStringID");
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int v);
struct cUIText;
extern char str_19game_opt[];
extern char str_kT_LANGAmerican[];
extern char str_kT_LANGFrench[];
extern char str_kT_LANGGerman[];
extern char str_kT_LANGSpanish[];
extern char str_kT_CMNMPH[];
extern char str_kT_CMNKPH[];
extern char str_kT_CMNOff[];
extern char str_kT_19Widescreen169[];
extern char str_kT_19WidescreenAnimorphic[];
extern char str_1_c[];
extern char str_2[];
extern char str_Menu[];
extern char* cFEStateOptionsGame_labelWidgetNameTable[];
extern char* cFEStateOptionsGame_labelTextIdTable[];
extern char* cFEStateOptionsGame_listBoxNameTable[];
extern char* cFEStateOptionsGame_helpTextIdTable[];
extern char* cFEStateOptionsGame_helpWidgetNameTable[];

extern tBEOptionDB cBEOptionInterface_mOption; // [O] cBEOptionInterface::mOption (be/beintoption.h)

// The option block as the options interface's inline getOptions returns it (a copy of the static mOption).
static inline tBEOptionDB Cfg_188F28()
{
    return cBEOptionInterface_mOption;
}

static inline void* find_188F28(cFEStateOptionsGame* self, char** names, int i)
{
    return cUIScreen_getObjectByHashName(((char*)self->mpScreen), GetHashValue32(names[((signed char*)&self->mLanguageSlot)[i]]));
}

static inline void setText_188F28(cFEStateOptionsGame* self, char** names, int i, char** ids)
{
    cUIText* t = (cUIText*)find_188F28(self, names, i);
    if (t != 0)
        t->setUnicodeStringByID(GetHashValue32(ids[i]));
}

/**
 * Creates the game options screen ("19game_opt") and fills its option rows.
 *
 * Row indices are item[0] = -1, item[1] = 1, item[2] = 2, so the language row (four kT_LANG entries) is
 * skipped. Row 1 gets MPH/KPH and selects the speed-unit setting (iUseMetricUnits); row 2
 * gets Off/16:9/anamorphic and selects the widescreen setting (iUseWidescreen). Each row also gets its title and help
 * text, the entry "1" is hidden but enabled, and the "Menu" selection starts at entry 1.
 */
void cFEStateOptionsGame::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, (this), GetHashValue32(str_19game_opt), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0)
        cUIScreen_playFrame(screen, 0, 0);
    cBE_getInterface_Fv(cBE_getBE(), 4);    // the options interface (its getOptions reads the static block)
    ((signed char*)&mLanguageSlot)[0] = -1;
    ((signed char*)&mLanguageSlot)[1] = 1;
    ((signed char*)&mLanguageSlot)[2] = 2;
    cUIThing* uiObj = (cUIThing*)cUIScreen_getObjectByHashName((char*)mpScreen, GetHashValue32(str_1_c));
    cUIScreen_getObjectByHashName((char*)mpScreen, GetHashValue32(str_2));
    uiObj->setVisible(0);
    uiObj->setStatic(1);
    void* menu = cUIScreen_getObjectByHashName((char*)mpScreen, GetHashValue32(str_Menu));
    if (menu != 0)
        cUIMenu_setSelectedByIndex(menu, 1);
    if (((signed char*)&mLanguageSlot)[0] >= 0) {
        void* w = find_188F28((this), cFEStateOptionsGame_listBoxNameTable, 0);
        if (w != 0) {
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_LANGAmerican), 0);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_LANGFrench), 1);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_LANGGerman), 2);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_LANGSpanish), 3);
            unsigned char sel;
            if (cUIListBox_getEntryByData(w, Cfg_188F28().iLanguage, &sel))
                cUIListBox_setCurrentEntryByIndex(w, sel);
        }
        {
            cUIText* label = (cUIText*)find_188F28((this), cFEStateOptionsGame_labelWidgetNameTable, 0);
            if (label != 0)
                label->setUnicodeStringByID(GetHashValue32(cFEStateOptionsGame_labelTextIdTable[0]));
        }
        {
            cUIText* label = (cUIText*)find_188F28((this), cFEStateOptionsGame_helpWidgetNameTable, 0);
            if (label != 0)
                label->setUnicodeStringByID(GetHashValue32(cFEStateOptionsGame_helpTextIdTable[0]));
        }
    }
    if (((signed char*)&mLanguageSlot)[1] >= 0) {
        void* w = find_188F28((this), cFEStateOptionsGame_listBoxNameTable, 1);
        if (w != 0) {
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNMPH), 0);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNKPH), 0);
            cUIListBox_setCurrentEntryByIndex(w, Cfg_188F28().iUseMetricUnits);
        }
        {
            cUIText* label = (cUIText*)find_188F28((this), cFEStateOptionsGame_labelWidgetNameTable, 1);
            if (label != 0)
                label->setUnicodeStringByID(GetHashValue32(cFEStateOptionsGame_labelTextIdTable[1]));
        }
        {
            cUIText* label = (cUIText*)find_188F28((this), cFEStateOptionsGame_helpWidgetNameTable, 1);
            if (label != 0)
                label->setUnicodeStringByID(GetHashValue32(cFEStateOptionsGame_helpTextIdTable[1]));
        }
    }
    if (((signed char*)&mLanguageSlot)[2] >= 0) {
        void* w = find_188F28((this), cFEStateOptionsGame_listBoxNameTable, 2);
        if (w != 0) {
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOff), 0);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_19Widescreen169), 0);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_19WidescreenAnimorphic), 0);
            cUIListBox_setCurrentEntryByIndex(w, Cfg_188F28().iUseWidescreen);
        }
        {
            cUIText* label = (cUIText*)find_188F28((this), cFEStateOptionsGame_labelWidgetNameTable, 2);
            if (label != 0)
                label->setUnicodeStringByID(GetHashValue32(cFEStateOptionsGame_labelTextIdTable[2]));
        }
        {
            cUIText* label = (cUIText*)find_188F28((this), cFEStateOptionsGame_helpWidgetNameTable, 2);
            if (label != 0)
                label->setUnicodeStringByID(GetHashValue32(cFEStateOptionsGame_helpTextIdTable[2]));
        }
    }
    PC_HOOK(options_game_screen, this);     // PC: entry "7" becomes the performance overlay's toggle (pc/options.cpp)
}
#endif

extern "C" void* cUIState_onGainFocus(void* self);

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the game-options state focus using the base cUIState_onGainFocus().
 */
void cFEStateOptionsGame::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_onPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBEOptionInterface_defaultGame(void* iface);
extern "C" void cFEStateOptionsGame_updateWidget(cFEStateOptionsGame* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_OpenSpeechLanguage(void* p, int a);
extern char str_111resetopts[];
extern char str_24screen_position[];
extern int cFEStateOptions_gameChangedFlag;

extern tBEOptionDB cBEOptionInterface_mOption; // [O] cBEOptionInterface::mOption (be/beintoption.h)


static inline int Is_189610(int id, char* s)
{
    return id == GetHashValue32(s);
}


static inline tBEOptionDB Cfg_189610()
{
    return cBEOptionInterface_mOption;
}

/**
 * Handles the results of the game options screen's popups: reset to defaults, screen position and video calibration.
 *
 * kONPOPUPCREATE does nothing. On kONPOPUPDESTROY the popup's answer is its virtual slot 23 (getData) with 2, nonzero
 * meaning accepted, and the popup is told apart by its mHashName (+0xC):
 * - "111resetopts" accepted: resets the game options to their defaults (cBEOptionInterface_defaultGame), sets the changed flag
 *   cFEStateOptions_gameChangedFlag, refreshes the widgets (cFEStateOptionsGame_updateWidget) and reloads the language audio (cSSXAudio_OpenSpeechLanguage on cAudioInterface_bxAudio's
 *   gSSXAudio, restart 1).
 * - "24screen_position" accepted: stores the popup's getData(0) and getData(1) into iHzDelta and iVtDelta of
 *   cBEOptionInterface_mOption, the horizontal and vertical screen offsets, and sets cFEStateOptions_gameChangedFlag.
 *   Declined: sends the stored iHzDelta and iVtDelta back to GrMan's SetScreenOffset (slot 12).
 * - 27 (the cFEPopupVideoCalibration popup) accepted: the same reset as "111resetopts" without the audio reload.
 *
 * After any kONPOPUPDESTROY it submits the option interface (cBE interface 4).
 *
 * @param popup  the popup state; its mHashName (+0xC) says which popup it is
 * @param event  popup event code (22 is handled; 21 and the rest are ignored)
 */
void cFEStateOptionsGame::onPopupEvent(cUIState* popup, unsigned int event)
{
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (event) {
    case cUIState::kONPOPUPCREATE:
        break;
    case cUIState::kONPOPUPDESTROY:
        if (Is_189610(popup->mHashName, str_111resetopts)) {
            if (popup->getData(2)) {
                cBEOptionInterface_defaultGame(iface);
                cFEStateOptions_gameChangedFlag = 1;
                updateWidget();
                cSSXAudio_OpenSpeechLanguage(cAudioInterface_bxAudio(), 1);
            }
        } else if (Is_189610(popup->mHashName, str_24screen_position)) {
            if (popup->getData(2)) {
                int hzOffset = (int)popup->getData(0);
                int vtOffset = (int)popup->getData(1);
                tBEOptionDB* gameOptions = &cBEOptionInterface_mOption;
                cFEStateOptions_gameChangedFlag = 1;
                gameOptions->iHzDelta = hzOffset;
                gameOptions->iVtDelta = vtOffset;
            } else {
                cPS2GraphicsMan* ps2GraphicsMan = GrMan;
#if RETAIL_VTABLES
                sVEntry<void(void*, int, int)>* vt = (sVEntry<void(void*, int, int)>*)VPTR_OF(cGraphicsMan, ps2GraphicsMan);
                char* thisp = (char*)ps2GraphicsMan + vt[12].delta;
                void (**pf)(void*, int, int) = &vt[12].fn;
                (*pf)(thisp, Cfg_189610().iHzDelta, Cfg_189610().iVtDelta);
#else
                ps2GraphicsMan->SetScreenOffset(Cfg_189610().iHzDelta, Cfg_189610().iVtDelta);
#endif /* RETAIL_VTABLES */
            }
        } else if (popup->mHashName == cFEPopupVideoCalibration::kStateID) {
            if (popup->getData(2)) {
                cBEOptionInterface_defaultGame(iface);
                cFEStateOptions_gameChangedFlag = 1;
                updateWidget();
            }
        }
        iface->submit();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Filters menu events on the game options screen: returns 0x100 for event 9 and 0x101 for every other event.
 *
 * The menu index the caller passes as a fourth argument is not declared.
 *
 * @param menu  the menu (unused)
 * @param event  menu event code
 * @return 0x100 or 0x101 (cUIMenu reply codes)
 */
int cFEStateOptionsGame::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_onWidgetPair);
#ifdef SKIP_ASM
/**
 * Returns 0x100 for any nonzero pair event on the game options screen, and 0 for event 0.
 *
 * @param pair  the pair widget (unused)
 * @param event  pair event code
 * @return 0x100 when @p event is nonzero, else 0
 */
int cFEStateOptionsGame::onWidgetPair(cUIPair* pair, unsigned int event)
{
    return event ? 0x100 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_OpenSpeechLanguage(void* p, int a);
extern "C" int cUIListBox_getCurrentEntryData(void* self);
extern "C" void cUIState_cUIState1(void* self, void* engine, void* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cUIStateStack_push(void* list, void* item);
extern char str_cFEPopupOptionReset[];
extern char str_cFEPopupScreenPos[];
extern char str_cFEPopupVideoCalibration[];
extern void* cFEPopupScreenPos_vtbl[];
extern void* cFEPopupVideoCalibration_vtbl[];
extern void* cFEPopupOptionReset_vtbl[];
extern char str_6[];
extern char str_7[];
extern char* cFEStateOptionsGame_listBoxNameTable[];
extern int cFEStateOptions_gameChangedFlag;

// cBEOptionInterface_mOption's first word (field names from On Tour's tBEOptionDB bitfields).
struct sGameCfg_189980 {
    unsigned int pad0 : 19;
    bool iUseMetricUnits : 1;           // bit 19: MPH (0) / KPH (1)
    unsigned int iUseWidescreen : 2;       // bits 20-21: off / 16:9 / anamorphic
    unsigned int iLanguage : 3;      // bits 22-24 (FELocale's language)
    unsigned int pad25 : 7;
    char rest[0x288 - 4];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the unit; view bound by asm label
extern sGameCfg_189980 cBEOptionInterface_mOption_189980 __asm__("cBEOptionInterface_mOption");

struct sVE_189980a {
    short delta;
    short index;
    void (*fn)(void*);
};
struct sVE_189980b {
    short delta;
    short index;
    void (*fn)(void*, char);
};


static inline int Is_189980(int id, char* s)
{
    return id == GetHashValue32(s);
}

static inline void Refresh_189980(cFEStateOptionsGame* self)
{
#if RETAIL_VTABLES
    cUIScreen* scr = self->mpScreen;
    sVE_189980a* vt = *(sVE_189980a**)((char*)scr + 0x48);
    cUIGroup* sub = &scr->mRootGroup;
    vt[16].fn(vthis(sub, vt[16]));
#else
    self->mpScreen->mRootGroup.updateLocale();
#endif /* RETAIL_VTABLES */
}

/**
 * Handles a widget event on the game options screen.
 *
 * kONOPTION pushes a cFEPopupOptionReset popup. kONNEXT opens cFEPopupScreenPos (entry "6") or
 * cFEPopupVideoCalibration (entry "7"). kONPREV (back) applies the options (interface 4 slot 1,
 * cSSXApp::activateBEOptions), sets the locale's language, refreshes and pushes the state from the engine's
 * custom interface (engine + 0x0) virtual slot 5, probably getPrevState.
 *
 * kONCHANGE (a list changed) stores the language, speed-unit or widescreen choice into the options block
 * cBEOptionInterface_mOption (the language also goes to the locale), re-applies the options and sets the changed flag
 * cFEStateOptions_gameChangedFlag. A null widget is ignored.
 *
 * @param widget  the widget the event is for (null: nothing happens)
 * @param event  UI event code (kONNEXT, kONPREV, kONOPTION or kONCHANGE are handled)
 */
void cFEStateOptionsGame::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (((char*)widget) == 0) {
        return;
    }
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (event) {
    case cUIState::kONOPTION: {
#if RETAIL_VTABLES
        char* popup = (char*)operator new(76, str_cFEPopupOptionReset, 0x100, 0);
        cUIState_cUIState1(popup, (char*)mpEngine, (this));
        *(void***)(popup + 8) = cFEPopupOptionReset_vtbl;
        ((cFEPopupOptionReset*)popup)->mAccept = 0;
#else
        cFEPopupOptionReset* popup = new (str_cFEPopupOptionReset, 0x100, 0) cFEPopupOptionReset(mpEngine, this);
#endif /* RETAIL_VTABLES */
        cUIStateStack_pushPopup(&mpEngine->mStateStack, popup);
        break;
    }
    case cUIState::kONNEXT:
        if (PC_HOOK_HANDLED(options_game_select, this, widget))
            break;                          // PC: entry "7" toggles the performance overlay (pc/options.cpp)
        if (Is_189980(widget->mHashName, str_6)) {
#if RETAIL_VTABLES
            char* popup = (char*)operator new(84, str_cFEPopupScreenPos, 0x100, 0);
            cUIState_cUIState1(popup, (char*)mpEngine, (this));
            *(void***)(popup + 8) = cFEPopupScreenPos_vtbl;
            ((cFEPopupScreenPos*)popup)->mY = 0;
            ((cFEPopupScreenPos*)popup)->mX = 0;
            ((cFEPopupScreenPos*)popup)->mAccept = 0;
#else
            cFEPopupScreenPos* popup = new (str_cFEPopupScreenPos, 0x100, 0) cFEPopupScreenPos(mpEngine, this);
#endif /* RETAIL_VTABLES */
            cUIStateStack_pushPopup(&mpEngine->mStateStack, popup);
        } else if (Is_189980(widget->mHashName, str_7)) {
#if RETAIL_VTABLES
            char* popup = (char*)operator new(76, str_cFEPopupVideoCalibration, 0x100, 0);
            cUIState_cUIState1(popup, (char*)mpEngine, (this));
            *(void***)(popup + 8) = cFEPopupVideoCalibration_vtbl;
            ((cUIState*)popup)->mHashName = cFEPopupVideoCalibration::kStateID;
#else
            cFEPopupVideoCalibration* popup =
                new (str_cFEPopupVideoCalibration, 0x100, 0) cFEPopupVideoCalibration(mpEngine, this);
#endif /* RETAIL_VTABLES */
            cUIStateStack_pushPopup(&mpEngine->mStateStack, popup);
        }
        break;
    case cUIState::kONPREV: {
        {
            iface->submit();
        }
        SSXApp->activateBEOptions();
        {
            cFELocale* locale = SSXApp->FELocale;
            locale->setLanguage(cBEOptionInterface_mOption_189980.iLanguage);
        }
        Refresh_189980((this));
        cUICustomInterface* custom = mpEngine->mpCustom;
        cUIState* nextState = custom->getPrevState(this, widget->mMiscData);
        if (nextState != 0) {
            cUIStateStack_push(&mpEngine->mStateStack, nextState);
        }
        break;
    }
    case cUIState::kONCHANGE:
        if (((signed char*)&mLanguageSlot)[0] >= 0 && Is_189980(widget->mHashName,
                cFEStateOptionsGame_listBoxNameTable[((signed char*)&mLanguageSlot)[0]])) {
            cBEOptionInterface_mOption_189980.iLanguage = cUIListBox_getCurrentEntryData(((char*)widget));
            cFELocale* locale = SSXApp->FELocale;
#if RETAIL_VTABLES
            sVE_189980b* vt = (sVE_189980b*)VPTR_OF(cUILocaleInterface, locale);
            void* thisp = vthis(locale, vt[3]);
            vt[3].fn(thisp, cUIListBox_getCurrentEntryData(((char*)widget)));
#else
            locale->setLanguage(cUIListBox_getCurrentEntryData(widget));
#endif /* RETAIL_VTABLES */
            Refresh_189980((this));
            cSSXAudio_OpenSpeechLanguage(cAudioInterface_bxAudio(), 1);
        }
        // the language-slot widgets are list boxes (their names come from the list box name table)
        if (((signed char*)&mLanguageSlot)[1] >= 0 && Is_189980(widget->mHashName,
                cFEStateOptionsGame_listBoxNameTable[((signed char*)&mLanguageSlot)[1]])) {
            bool on = static_cast<cUIListBox*>(widget)->mCurrentEntry;
            cBEOptionInterface_mOption_189980.iUseMetricUnits = on;
        }
        if (((signed char*)&mLanguageSlot)[2] >= 0 && Is_189980(widget->mHashName,
                cFEStateOptionsGame_listBoxNameTable[((signed char*)&mLanguageSlot)[2]])) {
            cBEOptionInterface_mOption_189980.iUseWidescreen = static_cast<cUIListBox*>(widget)->mCurrentEntry;
        }
        SSXApp->activateBEOptions();
        cFEStateOptions_gameChangedFlag = 1;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsGame_updateWidget);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int v);
extern "C" int cUIListBox_getCurrentEntryData(void* self);
extern char* cFEStateOptionsGame_listBoxNameTable[];


struct sVE_189D60a {
    short delta;
    short index;
    void (*fn)(void*);
};
struct sVE_189D60c {
    short delta;
    short index;
    void (*fn)(void*, int, int);
};


extern tBEOptionDB cBEOptionInterface_mOption; // [O] cBEOptionInterface::mOption (be/beintoption.h)

// The option block as the options interface's inline getOptions returns it (a copy of the static mOption).
static inline tBEOptionDB Cfg_189D60()
{
    return cBEOptionInterface_mOption;
}

static inline void* find_189D60(cFEStateOptionsGame* self, int i)
{
    return cUIScreen_getObjectByHashName(((char*)self->mpScreen), GetHashValue32(cFEStateOptionsGame_listBoxNameTable[((signed char*)&self->mLanguageSlot)[i]]));
}

/**
 * Pushes the current game options into the game options screen's widgets and applies them.
 *
 * The three list boxes are found on mpScreen (+0x40) by the names cFEStateOptionsGame_listBoxNameTable[item[i]] (item[0..2] at +0x48: language,
 * speed units and widescreen; a negative slot is skipped, as is a missing widget). Their current entries come from
 * cBEOptionInterface_mOption: item[0] from iLanguage (bits 22-24), whose selected entry data is also passed to
 * SSXApp->FELocale->setLanguage (slot 3) before the screen's root group's updateLocale (slot 16) runs; item[1] from
 * bit 19 (iUseMetricUnits, the speed-unit choice); item[2]
 * from bits 20-21 (iUseWidescreen).
 *
 * It then sends the screen offsets iHzDelta and iVtDelta to GrMan's SetScreenOffset (slot 12) and calls
 * cSSXApp::activateBEOptions. cFEStateOptionsGame_onPopupEvent calls it after resetting the options to their defaults.
 *
 */
void cFEStateOptionsGame::updateWidget()
{
    cFEStateOptionsGame* self = this;
    cBE_getInterface_Fv(cBE_getBE(), 4);    // the options interface (its getOptions reads the static block)
    if (((signed char*)&self->mLanguageSlot)[0] >= 0) {
        void* w = find_189D60(self, 0);
        if (w != 0) {
            cUIListBox_setCurrentEntryByIndex(w, Cfg_189D60().iLanguage);
            cFELocale* locale = SSXApp->FELocale;
#if RETAIL_VTABLES
            sVEntry<void(void*, char)>* vt = (sVEntry<void(void*, char)>*)VPTR_OF(cUILocaleInterface, locale);
            vt[3].fn(vthis(locale, vt[3]), cUIListBox_getCurrentEntryData(w));
#else
            locale->setLanguage(cUIListBox_getCurrentEntryData(w));
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
            cUIScreen* scr = self->mpScreen;
            sVE_189D60a* vt2 = *(sVE_189D60a**)((char*)scr + 0x48);
            cUIGroup* sub = &scr->mRootGroup;
            vt2[16].fn(vthis(sub, vt2[16]));
#else
            self->mpScreen->mRootGroup.updateLocale();
#endif /* RETAIL_VTABLES */
        }
    }
    if (((signed char*)&self->mLanguageSlot)[1] >= 0) {
        void* w = find_189D60(self, 1);
        if (w != 0)
            cUIListBox_setCurrentEntryByIndex(w, Cfg_189D60().iUseMetricUnits);
    }
    if (((signed char*)&self->mLanguageSlot)[2] >= 0) {
        void* w = find_189D60(self, 2);
        if (w != 0)
            cUIListBox_setCurrentEntryByIndex(w, Cfg_189D60().iUseWidescreen);
    }
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
#if RETAIL_VTABLES
    sVE_189D60c* vt = (sVE_189D60c*)VPTR_OF(cGraphicsMan, ps2GraphicsMan);
    char* thisp = (char*)ps2GraphicsMan + vt[12].delta;
    void (**pf)(void*, int, int) = &vt[12].fn;
    (*pf)(thisp, Cfg_189D60().iHzDelta, Cfg_189D60().iVtDelta);
#else
    ps2GraphicsMan->SetScreenOffset(Cfg_189D60().iHzDelta, Cfg_189D60().iVtDelta);
#endif /* RETAIL_VTABLES */
    SSXApp->activateBEOptions();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_cFEStateOptionsSound1);
#ifdef SKIP_ASM
extern int cFEStateOptions_soundChangedFlag;

/**
 * Constructs the sound options state (tag "cFEStateOptionsSound", 72 bytes), which cFECustom_getNextState creates for
 * state 29.
 *
 * Runs cUIState's constructor cUIState_cUIState with @p engine, stores cFEStateOptionsSound_vtbl in mVtbl (+0x8), sets
 * mHashName (+0xC) to 29 and clears the sound changed flag cFEStateOptions_soundChangedFlag.
 * cFEStateOptionsSound_cFEStateOptionsSound is the variant built with a null engine.
 *
 * @param engine  the UI engine
 */
cFEStateOptionsSound::cFEStateOptionsSound(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 29;
    cFEStateOptions_soundChangedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateOptionsSound_updateWidget(cFEStateOptionsSound* self);
extern char str_141advsettings[];
extern char str_ongroup[];
extern char str_fegroup[];
extern char str_7[];
extern int cFEStateNet_fePath;

/**
 * Creates the sound options screen ("141advsettings") and fills its widgets.
 *
 * Calls cFEStateOptionsSound_updateWidget, then shows "ongroup" and entry "7" (disabled) when cFEStateNet_fePath is
 * 1, and "fegroup" otherwise (cFEStateNet_fePath's meaning is unknown).
 */
void cFEStateOptionsSound::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_141advsettings), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    updateWidget();
    int on = cFEStateNet_fePath == cFEStateNet::kFEPathOnline;
    cUIThing* onObj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ongroup));
    if (onObj != 0) {
        onObj->setVisible(on);
    }
    cUIThing* offObj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_fegroup));
    if (offObj != 0) {
        offObj->setVisible(on ^ 1);
    }
    cUIThing* item7 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_7));
    if (item7 != 0) {
        item7->setVisible(on);
        item7->setStatic(on ^ 1);
    }
    PC_HOOK(options_sound_screen, this);    // PC: entry "7" is the music order's row (pc/options.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_onPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBEOptionInterface_defaultSound(void* iface);
extern "C" void cFEStateOptionsSound_setSoundMode(cFEStateOptionsSound* self, unsigned int mode);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_ApplyMusicVolume(void* snd, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* snd, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* snd, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* snd, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* snd, int v);
extern "C" void cFEStateOptionsSound_updateWidget(cFEStateOptionsSound* self);
extern char str_111resetopts[];
extern int cFEStateOptions_soundChangedFlag;

struct sSndCfg_18A3D8 {
    unsigned int sfxVol : 4;        // bits 0-3
    unsigned int musicVol : 4;      // bits 4-7
    unsigned int speechVol : 4;     // bits 8-11
    unsigned int output : 2;        // bits 12-13
    unsigned int pad14 : 2;
    int iUseArcadeSFX : 1;          // bit 16
    int iUseDJSpeech : 1;           // bit 17
    int pad18 : 14;
    char rest[0x288 - 4];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the unit; view bound by asm label
extern sSndCfg_18A3D8 cBEOptionInterface_mOption_18A3D8 __asm__("cBEOptionInterface_mOption");

static inline int Is_18A3D8(int id, char* s)
{
    return id == GetHashValue32(s);
}


static inline sSndCfg_18A3D8 Cfg_18A3D8()
{
    return cBEOptionInterface_mOption_18A3D8;
}

/**
 * Handles the sound options screen's reset popup: on acceptance it restores the default sound options and re-applies
 * them.
 *
 * Only kONPOPUPDESTROY from the popup hashed "111resetopts" does anything. When the popup's virtual slot 23 (getData)
 * with 2 is nonzero it resets the sound options (cBEOptionInterface_defaultSound, the sound step of
 * cBEOptionInterface_revert), switches the speaker mode to bits 12-13 (`output`) with
 * cFEStateOptionsSound_setSoundMode, re-applies the effects, speech and music volumes (cSSXAudio_ApplyMusicVolume,
 * cSSXAudio_SetSFXVolume, cSSXAudio_ApplySpeechVolume on gSSXAudio), bit 17 (`iUseDJSpeech`) through cSSXAudio_SetDJSpeech and bit 16
 * (`iUseArcadeSFX`) through cSSXAudio_SetArcadeSFX, and refreshes the widgets with cFEStateOptionsSound_updateWidget.
 *
 * It sets the sound changed flag cFEStateOptions_soundChangedFlag even when the reset is declined, unlike the game and HUD popup handlers.
 *
 * @param popup  the popup state; its mHashName (+0xC) is checked
 * @param event  popup event code (kONPOPUPDESTROY is handled)
 */
void cFEStateOptionsSound::onPopupEvent(cUIState* popup, unsigned int event)
{
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (event) {
    case cUIState::kONPOPUPCREATE:
        break;
    case cUIState::kONPOPUPDESTROY:
        if (Is_18A3D8(popup->mHashName, str_111resetopts)) {
            if (popup->getData(2)) {
                cBEOptionInterface_defaultSound(iface);
                setSoundMode(cBEOptionInterface_mOption_18A3D8.output);
                cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), Cfg_18A3D8().sfxVol);
                cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), Cfg_18A3D8().speechVol);
                cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), Cfg_18A3D8().musicVol);
                cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), Cfg_18A3D8().iUseDJSpeech != 0);
                cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), Cfg_18A3D8().iUseArcadeSFX != 0);
                updateWidget();
            }
            cFEStateOptions_soundChangedFlag = 1;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the sound-options state focus using the base cUIState_onGainFocus().
 */
void cFEStateOptionsSound::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Filters menu events on the sound options screen: 0x100 for kONMISC, 0 for kONNEXT, 0x101 for anything else.
 *
 * The menu index the caller passes as a fourth argument is not declared.
 *
 * @param menu  the menu (unused)
 * @param event  menu event code
 * @return 0x100, 0 or 0x101 (cUIMenu reply codes)
 */
int cFEStateOptionsSound::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kONNEXT:
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_onWidgetPair);
#ifdef SKIP_ASM
/**
 * Returns 0x100 for any nonzero pair event on the sound options screen, and 0 for event 0.
 *
 * @param pair  the pair widget (unused)
 * @param event  pair event code
 * @return 0x100 when @p event is nonzero, else 0
 */
int cFEStateOptionsSound::onWidgetPair(cUIPair* pair, unsigned int event)
{
    return event ? 0x100 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cUIState_cUIState1(void* self, void* engine, void* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cUIStateStack_push(void* list, void* item);
extern "C" int cUIListBox_getCurrentEntryData(void* self);
extern "C" void cFEStateOptionsSound_setSoundMode(cFEStateOptionsSound* self, unsigned int mode);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_ApplyMusicVolume(void* snd, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* snd, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* snd, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* snd, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* snd, int v);
extern char str_cFEPopupOptionReset[];
extern void* cFEPopupOptionReset_vtbl[];
extern char str_1lb[];
extern char str_2sl[];
extern char str_3sl[];
extern char str_4sl[];
extern char str_5lb[];
extern char str_6lb[];
extern char str_7lb[];
extern int cFEStateNet_fePath;
extern int cFEStateOptions_soundChangedFlag;

struct sSndCfg_18A8D0 {
    unsigned int sfxVol : 4;        // bits 0-3
    unsigned int musicVol : 4;      // bits 4-7
    unsigned int speechVol : 4;     // bits 8-11
    unsigned int output : 2;        // bits 12-13
    unsigned int pad14 : 2;
    int iUseArcadeSFX : 1;          // bit 16
    int iUseDJSpeech : 1;           // bit 17
    int iUseVOIP : 1;               // bit 18 [O] tBEOptionDB; [U] the "7lb" list, online path only
    int pad19 : 13;
    char rest[0x288 - 4];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the unit; view bound by asm label
extern sSndCfg_18A8D0 cBEOptionInterface_mOption_18A8D0 __asm__("cBEOptionInterface_mOption");



static inline int Is_18A8D0(int id, char* s)
{
    return id == GetHashValue32(s);
}

static inline sSndCfg_18A8D0 Cfg_18A8D0()
{
    return cBEOptionInterface_mOption_18A8D0;
}


/**
 * Handles a widget event on the sound options screen: the reset popup, leaving the screen and value changes.
 *
 * A null widget is ignored, and kONNEXT does nothing. kONOPTION pushes a cFEPopupOptionReset popup (vtable
 * cFEPopupOptionReset_vtbl) onto the engine's state stack. kONPREV (back) calls virtual slot 1 of the option interface
 * (cBE interface 4), re-applies the effects, speech and music volumes and the two switches (`iUseDJSpeech` through
 * cSSXAudio_SetDJSpeech, `iUseArcadeSFX` through cSSXAudio_SetArcadeSFX), then pushes the state that virtual slot 5 of
 * the engine's custom interface (engine + 0x0) returns for the widget's mMiscData.
 *
 * kONCHANGE (a value changed) stores the widget's value into cBEOptionInterface_mOption and applies it: "1lb" the
 * speaker mode `output` (cFEStateOptionsSound_setSoundMode), the sliders "2sl" `sfxVol` (cSSXAudio_ApplyMusicVolume), "3sl"
 * `speechVol` (cSSXAudio_SetSFXVolume) and "4sl" `musicVol` (cSSXAudio_ApplySpeechVolume) from the slider value at +0x74, "5lb" bit
 * 17 (cSSXAudio_SetDJSpeech) and "6lb" bit 16 (cSSXAudio_SetArcadeSFX); "7lb" sets bit 18 (`iUseVOIP`) only while
 * cFEStateNet_fePath is kFEPathOnline. Every kONCHANGE sets the sound changed flag cFEStateOptions_soundChangedFlag.
 *
 * @param widget  the widget the event is for (null: nothing happens)
 * @param event  UI event code (kONPREV, kONOPTION and kONCHANGE are handled)
 */
void cFEStateOptionsSound::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (((char*)widget) == 0)
        return;
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (event) {
    case cUIState::kONNEXT: // empty case; needed for the original compare-tree shape
        break;
    case cUIState::kONOPTION: {
#if RETAIL_VTABLES
        char* resetPopup = (char*)operator new(76, str_cFEPopupOptionReset, 0x100, 0);
        cUIState_cUIState1(resetPopup, (char*)mpEngine, (this));
        *(void***)(resetPopup + 8) = cFEPopupOptionReset_vtbl;
        ((cFEPopupOptionReset*)resetPopup)->mAccept = 0;
#else
        cFEPopupOptionReset* resetPopup = new (str_cFEPopupOptionReset, 0x100, 0) cFEPopupOptionReset(mpEngine, this);
#endif /* RETAIL_VTABLES */
        cUIStateStack_pushPopup(&mpEngine->mStateStack, resetPopup);
        break;
    }
    case cUIState::kONPREV: {
        {
            iface->submit();
        }
        cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), Cfg_18A8D0().sfxVol);
        cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), Cfg_18A8D0().speechVol);
        cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), Cfg_18A8D0().musicVol);
        cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), Cfg_18A8D0().iUseDJSpeech != 0);
        cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), Cfg_18A8D0().iUseArcadeSFX != 0);
        cUICustomInterface* custom = mpEngine->mpCustom;
        cUIState* nextState = custom->getPrevState(this, widget->mMiscData);
        if (nextState != 0)
            cUIStateStack_push(&mpEngine->mStateStack, nextState);
        break;
    }
    case cUIState::kONCHANGE:
        if (PC_HOOK_HANDLED(options_sound_change, this, widget))
            break;                          // PC: entry "7" sets the music order (pc/options.cpp)
        if (Is_18A8D0(widget->mHashName, str_1lb)) {
            cBEOptionInterface_mOption_18A8D0.output = cUIListBox_getCurrentEntryData(((char*)widget));
            setSoundMode(cUIListBox_getCurrentEntryData(((char*)widget)));
        }
        // the "Nsl" widgets are the volume sliders
        else if (Is_18A8D0(widget->mHashName, str_2sl)) {
            unsigned char vol = (unsigned char)static_cast<cUISlider*>(widget)->mValue;
            cBEOptionInterface_mOption_18A8D0.sfxVol = vol;
            cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), Cfg_18A8D0().sfxVol);
        }
        else if (Is_18A8D0(widget->mHashName, str_3sl)) {
            unsigned char vol = (unsigned char)static_cast<cUISlider*>(widget)->mValue;
            cBEOptionInterface_mOption_18A8D0.speechVol = vol;
            cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), Cfg_18A8D0().speechVol);
        }
        else if (Is_18A8D0(widget->mHashName, str_4sl)) {
            unsigned char vol = (unsigned char)static_cast<cUISlider*>(widget)->mValue;
            cBEOptionInterface_mOption_18A8D0.musicVol = vol;
            cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), Cfg_18A8D0().musicVol);
        }
        else if (Is_18A8D0(widget->mHashName, str_5lb)) {
            cBEOptionInterface_mOption_18A8D0.iUseDJSpeech = cUIListBox_getCurrentEntryData(((char*)widget)) != 0;
            cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), Cfg_18A8D0().iUseDJSpeech != 0);
        }
        else if (Is_18A8D0(widget->mHashName, str_6lb)) {
            cBEOptionInterface_mOption_18A8D0.iUseArcadeSFX = cUIListBox_getCurrentEntryData(((char*)widget)) != 0;
            cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), Cfg_18A8D0().iUseArcadeSFX != 0);
        }
        bool on = cFEStateNet_fePath == cFEStateNet::kFEPathOnline;
        if (on && Is_18A8D0(widget->mHashName, str_7lb))
            cBEOptionInterface_mOption_18A8D0.iUseVOIP = cUIListBox_getCurrentEntryData(((char*)widget)) != 0;
        cFEStateOptions_soundChangedFlag = 1;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_updateWidget);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" int cUIListBox_addEntryByStringID_i(void* box, int id, int idx) __asm__("cUIListBox_addEntryByStringID");
extern "C" void cUIListBox_deleteAllEntries(void* box);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int v);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
int cSSXAudio_GetCurrentSoundMode(void* snd) __asm__("cSSXAudio_GetCurrentSoundMode__FPv");
extern "C" void cSSXAudio_ApplyMusicVolume(void* snd, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* snd, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* snd, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* snd, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* snd, int v);
extern char str_kT_CMNOff[];
extern char str_kT_20SpeakerStereo[];
extern char str_kT_20SpeakerSurround[];
extern char str_kT_20SpeakerMono[];
extern char str_kT_20SpeakerDTS[];
extern char str_kT_CMNOn[];
extern char str_1lb[];
extern char str_2sl[];
extern char str_3sl[];
extern char str_4sl[];
extern char str_5lb[];
extern char str_6lb[];
extern char str_7lb[];
extern int cFEStateNet_fePath;

struct sSndCfg_18B380 {
    unsigned int sfxVol : 4;        // bits 0-3
    unsigned int musicVol : 4;      // bits 4-7
    unsigned int speechVol : 4;     // bits 8-11
    unsigned int output : 2;        // bits 12-13
    unsigned int pad14 : 2;
    int iUseArcadeSFX : 1;          // bit 16
    int iUseDJSpeech : 1;           // bit 17
    int iUseVOIP : 1;               // bit 18 [O] tBEOptionDB; [U] the "7lb" list, online path only
    int pad19 : 13;
    char rest[0x288 - 4];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the unit; view bound by asm label
extern sSndCfg_18B380 cBEOptionInterface_mOption_18B380 __asm__("cBEOptionInterface_mOption");

static inline sSndCfg_18B380 Cfg_18B380()
{
    return cBEOptionInterface_mOption_18B380;
}

// The same settings word with unsigned flag bits, as the options interface's inline getOptions returns it.
struct sSndOpts_18B380 {
    unsigned int sfxVol : 4;        // bits 0-3
    unsigned int musicVol : 4;      // bits 4-7
    unsigned int speechVol : 4;     // bits 8-11
    unsigned int output : 2;        // bits 12-13
    unsigned int pad14 : 2;
    unsigned int iUseArcadeSFX : 1; // bit 16
    unsigned int iUseDJSpeech : 1;  // bit 17
    unsigned int iUseVOIP : 1;      // bit 18 [O] tBEOptionDB; [U] the "7lb" list, online path only
    unsigned int pad19 : 13;
    char rest[0x288 - 4];
};

// PORT: reinterprets the settings global with unsigned flag bits (cBEOptionInterface::getOptions)
static inline sSndOpts_18B380 Opts_18B380()
{
    return *(sSndOpts_18B380*)&cBEOptionInterface_mOption_18B380;
}


static inline void* Find_18B380(cFEStateOptionsSound* self, char* name)
{
    return cUIScreen_getObjectByHashName(((char*)self->mpScreen), GetHashValue32(name));
}

/**
 * Fills the sound options widgets from the current sound settings and applies them.
 *
 * "1lb" lists stereo/surround/mono/DTS and selects the sound manager's current mode (cSSXAudio_GetCurrentSoundMode); the
 * sliders "2sl", "3sl", "4sl" (range 12) show the effects, speech and music volumes and push them to the
 * sound manager (cAudioInterface_bxAudio); "5lb" and "6lb" are off/on switches applied the same way; "7lb" is filled
 * only when cFEStateNet_fePath is 1.
 *
 * @param vself  the cFEStateOptionsSound state
 */
// Sound options screen: fills the option widgets from the current sound settings.
void cFEStateOptionsSound::updateWidget()
{
    cFEStateOptionsSound* self = this;
    cBE_getInterface_Fv(cBE_getBE(), 4);    // the options interface (its getOptions reads the static block)
    {
    char* w = (char*)Find_18B380(self, str_1lb);
    if (w != 0) {
        cUIListBox_deleteAllEntries(w);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_20SpeakerStereo), 0);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_20SpeakerSurround), 1);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_20SpeakerMono), 2);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_20SpeakerDTS), 3);
        unsigned char sel;
        if (cUIListBox_getEntryByData(w, cSSXAudio_GetCurrentSoundMode(cAudioInterface_bxAudio()), &sel))
            cUIListBox_setCurrentEntryByIndex(w, sel);
    }
    }
    {
    char* w = (char*)Find_18B380(self, str_2sl);
    if (w != 0) {
        *(int*)(w + 0x78) = 12;
        *(int*)(w + 0x74) = Opts_18B380().sfxVol;
        cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), Cfg_18B380().sfxVol);
    }
    }
    {
    char* w = (char*)Find_18B380(self, str_3sl);
    if (w != 0) {
        *(int*)(w + 0x78) = 12;
        *(int*)(w + 0x74) = Opts_18B380().speechVol;
        cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), Cfg_18B380().speechVol);
    }
    }
    {
    char* w = (char*)Find_18B380(self, str_4sl);
    if (w != 0) {
        *(int*)(w + 0x78) = 12;
        *(int*)(w + 0x74) = Opts_18B380().musicVol;
        cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), Cfg_18B380().musicVol);
    }
    }
    {
    char* w = (char*)Find_18B380(self, str_5lb);
    if (w != 0) {
        cUIListBox_deleteAllEntries(w);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOff), 0);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOn), 1);
        unsigned char sel;
        if (cUIListBox_getEntryByData(w, Opts_18B380().iUseDJSpeech, &sel))
            cUIListBox_setCurrentEntryByIndex(w, sel);
        cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), Cfg_18B380().iUseDJSpeech != 0);
    }
    }
    {
    char* w = (char*)Find_18B380(self, str_6lb);
    if (w != 0) {
        cUIListBox_deleteAllEntries(w);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOff), 0);
        cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOn), 1);
        unsigned char sel;
        if (cUIListBox_getEntryByData(w, Opts_18B380().iUseArcadeSFX, &sel))
            cUIListBox_setCurrentEntryByIndex(w, sel);
        cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), Cfg_18B380().iUseArcadeSFX != 0);
    }
    }
    bool on = cFEStateNet_fePath == cFEStateNet::kFEPathOnline;
    if (on) {
        char* w = (char*)Find_18B380(self, str_7lb);
        if (w != 0) {
            cUIListBox_deleteAllEntries(w);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOff), 0);
            cUIListBox_addEntryByStringID_i(w, GetHashValue32(str_kT_CMNOn), 1);
            unsigned char sel;
            if (cUIListBox_getEntryByData(w, Opts_18B380().iUseVOIP, &sel))
                cUIListBox_setCurrentEntryByIndex(w, sel);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSound_setSoundMode);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" int cSSXAudio_GetMusicVolumeSetting(void* snd);
extern "C" int cSSXAudio_GetSFXVolume(void* snd);
extern "C" int cSSXAudio_GetSpeechVolumeSetting(void* snd);
extern "C" void cSSXAudio_FrontEndPurge(void* snd);
extern "C" void SSXAUDIO_DeInit();
extern "C" void SSXAUDIO_Init(int mode);
extern "C" void cSSXAudio_ApplyMusicVolume(void* snd, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* snd, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* snd, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* snd, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* snd, int v);
extern "C" void cSSXAudio_FrontEndLoad(void* snd);



/**
 * Switches the audio output mode and, when the audio device accepts it, restarts the audio system in that mode.
 *
 * @p mode is mapped to an audio mode (eSOUNDDEF_MODE): kSpeakerStereo to keSOUNDDEF_MODE_STEREO, kSpeakerSurround to
 * keSOUNDDEF_MODE_DOLBYSURROUND, kSpeakerMono to keSOUNDDEF_MODE_MONO, kSpeakerDTS to the unnamed mode 3, anything else
 * to keSOUNDDEF_MODE_STEREO. The device object is reached from gSSXAudio (cAudioInterface_bxAudio) + 0x118 through two
 * loads and then +0x1D8; its virtual slot 2 (probably the sound manager's SetMode) is asked to take the audio mode, and
 * only keSOUNDMANAGER_SETMODE_RESTART goes on.
 *
 * The restart saves the effects, speech and music levels (cSSXAudio_GetMusicVolumeSetting, cSSXAudio_GetSFXVolume, cSSXAudio_GetSpeechVolumeSetting, 0-11 scale), the
 * switches at gSSXAudio + 0x62B8 (cSSXAudio_SetDJSpeech's flag) and + 0x62B4 (cSSXAudio_SetArcadeSFX's flag) and the word at + 0x534;
 * calls cSSXAudio_FrontEndPurge, SSXAUDIO_DeInit and SSXAUDIO_Init(audio mode); re-applies the volumes (cSSXAudio_ApplyMusicVolume,
 * cSSXAudio_SetSFXVolume, cSSXAudio_ApplySpeechVolume), the two switches (cSSXAudio_SetDJSpeech, cSSXAudio_SetArcadeSFX) and cSSXAudio_FrontEndLoad; and
 * finally passes the saved + 0x534 word to virtual slot 4 of the sub-object at gSSXAudio + 0x118 (its vtable pointer is
 * at + 0x5558).
 *
 * @param mode  the speaker list choice ("1lb" entry data): kSpeakerStereo .. kSpeakerDTS
 */
void cFEStateOptionsSound::setSoundMode(unsigned int mode)
{
    int audioMode;
    switch (mode) {
    case kSpeakerSurround:
        audioMode = keSOUNDDEF_MODE_DOLBYSURROUND;
        break;
    case kSpeakerMono:
        audioMode = keSOUNDDEF_MODE_MONO;
        break;
    case kSpeakerDTS:
        audioMode = 3;
        break;
    case kSpeakerStereo:
    default:
        audioMode = keSOUNDDEF_MODE_STEREO;
        break;
    }
    if (cAudioInterface_bxAudio()->SetMode(audioMode) == keSOUNDMANAGER_SETMODE_RESTART) {
        float sfxVolume = cSSXAudio_GetMusicVolumeSetting(cAudioInterface_bxAudio());
        float speechVolume = cSSXAudio_GetSFXVolume(cAudioInterface_bxAudio());
        float musicVolume = cSSXAudio_GetSpeechVolumeSetting(cAudioInterface_bxAudio());
        int djSpeech = cAudioInterface_bxAudio()->mDJSpeech;
        int arcadeSfx = cAudioInterface_bxAudio()->mArcadeSFX;
        int saved534 = cAudioInterface_bxAudio()->mMusicState;
        cSSXAudio_FrontEndPurge(cAudioInterface_bxAudio());
        SSXAUDIO_DeInit();
        SSXAUDIO_Init(audioMode);
        cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), (int)sfxVolume);
        cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), (int)speechVolume);
        cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), (int)musicVolume);
        cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), djSpeech);
        cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), arcadeSfx);
        cSSXAudio_FrontEndLoad(cAudioInterface_bxAudio());
        cSSXAudio* snd = cAudioInterface_bxAudio();
        cMusicSys& sub = *snd;
        snd->SetMusicState(saved534);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_cFEStateOptionsHUD1);
#ifdef SKIP_ASM
extern int cFEStateOptions_hudChangedFlag;

/**
 * Constructs the HUD options state (tag "cFEStateOptionsHUD", 72 bytes), which cFECustom_getNextState creates for state
 * 30.
 *
 * Runs cUIState's constructor cUIState_cUIState with @p engine, stores the vtable cFEStateOptionsHUD_vtbl in mVtbl
 * (+0x8), sets mHashName (+0xC) to 0x1E and clears the HUD changed flag cFEStateOptions_hudChangedFlag.
 * cFEStateOptionsHUD_cFEStateOptionsHUD is the variant built with a null engine.
 *
 * @param engine  the UI engine
 */
cFEStateOptionsHUD::cFEStateOptionsHUD(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 0x1E;
    cFEStateOptions_hudChangedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_21hud_opt[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateOptionsHUD_updateWidget(cFEStateOptionsHUD* self);

/**
 * Creates the HUD options screen ("21hud_opt"), plays its frame 0 and fills its menu with cFEStateOptionsHUD_updateWidget.
 *
 * The screen comes from cUIEngine_addScreenByHashName on the engine (+0x10) and is stored in mpScreen (+0x40); a
 * missing screen is not played, but cFEStateOptionsHUD_updateWidget runs either way.
 */
void cFEStateOptionsHUD::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_21hud_opt), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    updateWidget();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the HUD options state focus using the base cUIState_onGainFocus().
 */
void cFEStateOptionsHUD::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_onPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_111resetopts[];
extern int cFEStateOptions_hudChangedFlag;
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBEOptionInterface_defaultHUD(void* self);
extern "C" void cFEStateOptionsHUD_updateWidget(cFEStateOptionsHUD* self);

/**
 * Handles the HUD options screen's reset popup: on acceptance it restores the default HUD options.
 *
 * Only kONPOPUPDESTROY from the popup hashed "111resetopts" does anything: when the popup's virtual slot 23 (getData)
 * with 2 is nonzero it resets the HUD options (cBEOptionInterface_defaultHUD, the HUD step of
 * cBEOptionInterface_revert, on cBE interface 4), refreshes the menu (cFEStateOptionsHUD_updateWidget) and sets the HUD
 * changed flag cFEStateOptions_hudChangedFlag.
 *
 * @param widget  the popup state (despite the name); its mHashName (+0xC) is checked
 * @param msg  popup event code (kONPOPUPDESTROY is handled)
 */
void cFEStateOptionsHUD::onPopupEvent(cUIState* widget, unsigned int msg)
{
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (msg) {
    case cUIState::kONPOPUPCREATE:
        break;
    case cUIState::kONPOPUPDESTROY: {
        int popupHash = widget->mHashName;
        if (popupHash == GetHashValue32(str_111resetopts)) {
            if ((int)widget->getData(2) != 0) {
                cBEOptionInterface_defaultHUD(iface);
                updateWidget();
                cFEStateOptions_hudChangedFlag = 1;
            }
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Filters menu events on the HUD options screen: 0x100 for kONMISC, 0 for kONNEXT, 0x101 for anything else.
 *
 * The menu index the caller passes as a fourth argument is not declared.
 *
 * @param menu  the menu (unused)
 * @param event  menu event code
 * @return 0x100, 0 or 0x101 (cUIMenu reply codes)
 */
int cFEStateOptionsHUD::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kONNEXT:
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cUIState_cUIState1(void* self, void* engine, void* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cUIStateStack_push(void* list, void* item);
extern char str_cFEPopupOptionReset[];
extern void* cFEPopupOptionReset_vtbl[];
extern int cFEStateOptions_hudChangedFlag;

struct sOptions_C2A0 {
    unsigned int pad0 : 30;
    unsigned int mode : 2;
    int data[(0x288 - 4) / 4];
};
extern sOptions_C2A0 cBEOptionInterface_mOption_C2A0 __asm__("cBEOptionInterface_mOption");


static inline int Is_0018C2A0(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Handles a widget event on the HUD options screen: the reset popup, leaving the screen and highlighting a HUD choice.
 *
 * A null widget is ignored. kONOPTION pushes a cFEPopupOptionReset popup (vtable cFEPopupOptionReset_vtbl). kONPREV
 * (back) calls virtual slot 1 of the option interface (cBE interface 4) and pushes the state that virtual slot 5 of the
 * engine's custom interface (engine + 0x0) returns for the widget's mMiscData.
 *
 * kONGAINFOCUS (item focused) shows the item (its virtual slot 9, setVisible, with 1), sets the HUD changed flag
 * cFEStateOptions_hudChangedFlag and stores the item's mMiscData (+0x18, read as a byte) into bits 30-31 of cBEOptionInterface_mOption (the
 * view's `mode`). kONLOSEFOCUS (focus lost) hides the item when it is "1", "2" or "3" (str_1_c, str_2,
 * str_3).
 *
 * @param widget  the widget the event is for (null: nothing happens)
 * @param event  UI event code (kONGAINFOCUS, kONLOSEFOCUS, kONPREV and kONOPTION are handled)
 */
void cFEStateOptionsHUD::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (((char*)widget) == 0) {
        return;
    }
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (event) {
    case cUIState::kONOPTION: {
#if RETAIL_VTABLES
        char* resetPopup = (char*)operator new(76, str_cFEPopupOptionReset, 0x100, 0);
        cUIState_cUIState1(resetPopup, mpEngine, ((char*)this));
        *(void***)(resetPopup + 8) = cFEPopupOptionReset_vtbl;
        *(char*)(resetPopup + 0x48) = 0;
#else
        cFEPopupOptionReset* resetPopup = new (str_cFEPopupOptionReset, 0x100, 0) cFEPopupOptionReset(mpEngine, this);
#endif /* RETAIL_VTABLES */
        cUIStateStack_pushPopup(&mpEngine->mStateStack, resetPopup);
        break;
    }
    case cUIState::kONPREV: {
        iface->submit();
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, widget->mMiscData);
        if (nextState != 0) {
            cUIStateStack_push(&mpEngine->mStateStack, nextState);
        }
        break;
    }
    case cUIState::kONGAINFOCUS: {
        widget->setVisible(1);
        cFEStateOptions_hudChangedFlag = 1;
        cBEOptionInterface_mOption_C2A0.mode = *(unsigned char*)&widget->mMiscData;
        break;
    }
    case cUIState::kONLOSEFOCUS:
        if (Is_0018C2A0(widget->mHashName, str_1_c) || Is_0018C2A0(widget->mHashName, str_2) ||
            Is_0018C2A0(widget->mHashName, str_3)) {
            widget->setVisible(0);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsHUD_updateWidget);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern char str_Menu[];

struct sName_C478 {
    char s[2];
};
extern char str_1_c[];

struct sOptions_C478 {
    unsigned int pad0 : 30;
    unsigned int mode : 2;
    int data[(0x288 - 4) / 4];
};
extern sOptions_C478 cBEOptionInterface_mOption_C478 __asm__("cBEOptionInterface_mOption");

static inline int optMode_C478(sOptions_C478 o)
{
    return o.mode;
}



/**
 * Fills the HUD options menu: tags items "1" to "3" with their index and shows and selects the one for the current HUD
 * setting.
 *
 * Finds "Menu" on mpScreen (+0x40) and looks up items "1", "2", "3" with the menu's virtual slot 14
 * (getObjectByHashName). Each item found gets its index (0-2) in mMiscData (+0x18); the item whose index equals bits
 * 30-31 of cBEOptionInterface_mOption (the view's `mode`) is shown (virtual slot 9, setVisible) and selected
 * (cUIMenu_setSelectedByIndex), the others are hidden. Finally it clears bit 0 of the menu's mAttr (+0x14; mOrientation
 * in On Tour's tAttrThing). The option interface (cBE interface 4) is fetched but not used.
 *
 */
void cFEStateOptionsHUD::updateWidget()
{
    cBE_getInterface_Fv(cBE_getBE(), 4);
    sName_C478 name = *(sName_C478*)str_1_c;
    cUIThing* menu = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Menu));
    if (menu != 0) {
        int i;
        for (i = 0; i < 3; i++) {
            name.s[0] = '1' + i;
#if RETAIL_VTABLES
            sVEntry<cUIThing*(void*, int)>* vt = *(sVEntry<cUIThing*(void*, int)>**)((char*)menu + 8);
            cUIThing* item = vt[14].fn(vthis(menu, vt[14]), GetHashValue32(name.s));
#else
            cUIThing* item = menu->getObjectByHashName(GetHashValue32(name.s));
#endif /* RETAIL_VTABLES */
            if (((char*)item) != 0) {
                item->mMiscData = i;
                if (i == optMode_C478(cBEOptionInterface_mOption_C478)) {
                    item->setVisible(1);
                    cUIMenu_setSelectedByIndex(menu, i);
                } else {
                    item->setVisible(0);
                }
            }
        }
        menu->mAttr.mOrientation = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_cFEStateOptionsController1);
#ifdef SKIP_ASM
extern int cFEStateOptions_controllerChangedFlag;

/**
 * Constructs the controller options state (tag "cFEStateOptionsController", 84 bytes), which cFECustom_getNextState
 * creates for state 31.
 *
 * Runs cUIState's constructor cUIState_cUIState with @p engine, stores cFEStateOptionsController_vtbl in mVtbl (+0x8),
 * sets mHashName (+0xC) to 0x1F, clears the byte at +0x50 (the pads whose test vibration is running) and clears the
 * controller changed flag cFEStateOptions_controllerChangedFlag.
 *
 * @param engine  the UI engine
 */
cFEStateOptionsController::cFEStateOptionsController(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 0x1F;
    mVibrateOn = 0;
    cFEStateOptions_controllerChangedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onCreateScreen);
#ifdef SKIP_ASM
extern "C" void cUIListBox_addEntryByStringID(void* box, int id, int idx);
extern "C" void cFEStateOptionsController_vibratePad(cFEStateOptionsController* self, int idx, float x, float y);
extern "C" void cFEStateOptionsController_updateWidget(cFEStateOptionsController* self);
extern char str_22control[];
extern char str_1lb[];
extern char str_2lb[];
extern char str_3lb[];
extern char str_4lb[];
extern char str_kT_CMNOff[];
extern char str_kT_CMNOn[];
extern char str_kT_20PresetDefault[];
extern char str_kT_OVRCMNPro[];

/**
 * Creates the controller options screen ("22control") and fills its lists.
 *
 * Clears +0x48 and +0x4C, gives "1lb" and "2lb" off/on entries and "3lb"/"4lb" default/pro preset entries,
 * calls cFEStateOptionsController_vibratePad(self, pad, 0, 0) for pads 0 and 1 (probably vibratePad, stopping vibration) and then
 * cFEStateOptionsController_updateWidget (probably updateWidget).
 */
void cFEStateOptionsController::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_22control), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    mTimer[1] = 0;
    mTimer[0] = 0;
    void* listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_1lb));
    if (listBox != 0) {
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_CMNOff), 0);
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_CMNOn), 1);
    }
    listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_2lb));
    if (listBox != 0) {
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_CMNOff), 0);
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_CMNOn), 1);
    }
    listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_3lb));
    if (listBox != 0) {
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_20PresetDefault), 0);
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_OVRCMNPro), 1);
    }
    listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_4lb));
    if (listBox != 0) {
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_20PresetDefault), 0);
        cUIListBox_addEntryByStringID(listBox, GetHashValue32(str_kT_OVRCMNPro), 1);
    }
    float zero = 0.0f;
    vibratePad(0, zero, zero);
    vibratePad(1, zero, zero);
    updateWidget();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onDestroyScreen);
#ifdef SKIP_ASM
extern "C" void cFEStateOptionsController_vibratePad(cFEStateOptionsController* self, int idx, float x, float y);

/**
 * Sets both controllers' output channels to zero, then destroys the controller-options state's screens.
 *
 * Calls vibratePad(pad, 0, 0) for pads 0 and 1; for a pad whose device reports state 2 that sets both
 * of its output channels to 0, which probably stops any vibration. cUIState_onDestroyScreen() then destroys the
 * state's screen list.
 */
void cFEStateOptionsController::onDestroyScreen()
{
    vibratePad(0, 0.0f, 0.0f);
    vibratePad(1, 0.0f, 0.0f);
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_defaultCtrl(void* self);
extern "C" void cFEStateOptionsController_updateWidget(cFEStateOptionsController* self);
extern "C" void cFEStateOptionsController_vibratePad(cFEStateOptionsController* self, int idx, float x, float y);
extern char str_111resetopts[];
extern int cFEStateOptions_controllerChangedFlag;

static inline int Is_0018C910(int id, char* s) { return id == GetHashValue32(s); }

class cUIObj_18C910 {
public:
    int pad[2];
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual int getData(int a);
};

/**
 * Handles the controller options screen's popups: stops both pads' vibration when one opens and restores the default
 * controller settings on an accepted reset.
 *
 * kONPOPUPCREATE calls cFEStateOptionsController_vibratePad(this, pad, 0, 0) for pads 0 and 1, setting both of their
 * motor levels to 0. kONPOPUPDESTROY from the popup hashed "111resetopts", when its virtual slot 23 (getData) with 2 is
 * nonzero, resets the controller settings (cBENewPlayerInterface_defaultCtrl on the player interface, cBE interface 1),
 * refreshes the widgets (cFEStateOptionsController_updateWidget) and sets the controller changed flag cFEStateOptions_controllerChangedFlag.
 *
 * @param obj  the popup state; its mHashName (+0xC) is checked
 * @param msg  popup event code (kONPOPUPCREATE and kONPOPUPDESTROY are handled)
 */
void cFEStateOptionsController::onPopupEvent(cUIState* obj, unsigned int msg)
{
    void* pi = cBE_getInterface_Fv(cBE_getBE(), 1);
    switch (msg) {
    case cUIState::kONPOPUPCREATE: {
        float zero = 0.0f;
        vibratePad(0, zero, zero);
        vibratePad(1, zero, zero);
        break;
    }
    case cUIState::kONPOPUPDESTROY:
        if (Is_0018C910(obj->mHashName, str_111resetopts)) {
            if (obj->getData(2) != 0) {
                cBENewPlayerInterface_defaultCtrl(pi);
                updateWidget();
                cFEStateOptions_controllerChangedFlag = 1;
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cUIState_cUIState1(void* self, void* engine, void* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cUIStateStack_push(void* list, void* item);
extern "C" int cUIListBox_getCurrentEntryData(void* self);
extern "C" void cBENewPlayerInterface_setUseDualShock(void* self, int index, int value);
extern "C" void cBENewPlayerInterface_setControllerMapping(void* self, int index, int value);
extern "C" int cBENewPlayerInterface_getUseDualShock(void* iface, int a1);
extern "C" void cFEStateOptionsController_displayPadConfig(cFEStateOptionsController* self, int on);
extern "C" void cFEStateOptionsController_vibratePad(cFEStateOptionsController* self, int idx, float x, float y);
extern char str_cFEPopupOptionReset[];
extern void* cFEPopupOptionReset_vtbl[];
extern char str_1lb[];
extern char str_2lb[];
extern char str_3lb[];
extern char str_4lb[];
extern int cFEStateOptions_controllerChangedFlag;


static inline int Is_0018CA10(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Handles a widget event on the controller options screen: the reset popup, leaving the screen and setting changes.
 *
 * A null widget is ignored. kONOPTION pushes a cFEPopupOptionReset popup (vtable cFEPopupOptionReset_vtbl). kONPREV
 * (back) calls virtual slot 1 of the player interface (cBE interface 1) and pushes the state that virtual slot 5 of the
 * engine's custom interface (engine + 0x0) returns for the widget's mMiscData.
 *
 * kONCHANGE (a value changed): "1lb" and "2lb" set pad 0's or pad 1's vibration flag
 * (cBENewPlayerInterface_setUseDualShock) to the chosen entry; when the flag reads back set
 * (cBENewPlayerInterface_getUseDualShock) the pad buzzes (cFEStateOptionsController_vibratePad with 10, 10), its timer
 * (+0x48 for pad 0, +0x4C for pad 1) is set to 60 and its bit (1 or 2) is set in +0x50 so
 * cFEStateOptionsController_onUpdate stops it later; otherwise its motors are set to 0. "3lb" and "4lb" store pad 0's
 * or pad 1's button layout (cBENewPlayerInterface_setControllerMapping) and show the default or pro layout picture
 * (cFEStateOptionsController_displayPadConfig with entry data == 0). Every kONCHANGE sets the controller changed flag
 * cFEStateOptions_controllerChangedFlag.
 *
 * @param widget  the widget the event is for (null: nothing happens)
 * @param event  UI event code (kONPREV, kONOPTION and kONCHANGE are handled)
 */
void cFEStateOptionsController::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (((char*)widget) == 0) {
        return;
    }
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
    switch (event) {
    case cUIState::kONOPTION: {
#if RETAIL_VTABLES
        char* resetPopup = (char*)operator new(76, str_cFEPopupOptionReset, 0x100, 0);
        cUIState_cUIState1(resetPopup, mpEngine, ((char*)this));
        *(void***)(resetPopup + 8) = cFEPopupOptionReset_vtbl;
        *(char*)(resetPopup + 0x48) = 0;
#else
        cFEPopupOptionReset* resetPopup = new (str_cFEPopupOptionReset, 0x100, 0) cFEPopupOptionReset(mpEngine, this);
#endif /* RETAIL_VTABLES */
        cUIStateStack_pushPopup(&mpEngine->mStateStack, resetPopup);
        break;
    }
    case cUIState::kONPREV: {
        iface->submit();
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, widget->mMiscData);
        if (nextState != 0) {
            cUIStateStack_push(&mpEngine->mStateStack, nextState);
        }
        break;
    }
    case cUIState::kONCHANGE:
        if (Is_0018CA10(widget->mHashName, str_1lb)) {
            cBENewPlayerInterface_setUseDualShock(iface, 0, cUIListBox_getCurrentEntryData(((char*)widget)) != 0);
            if (cBENewPlayerInterface_getUseDualShock(iface, 0)) {
                vibratePad(0, 10.0f, 10.0f);
                mTimer[0] = 0x3C;
                mVibrateOn |= 1;
            } else {
                vibratePad(0, 0.0f, 0.0f);
            }
        } else if (Is_0018CA10(widget->mHashName, str_2lb)) {
            cBENewPlayerInterface_setUseDualShock(iface, 1, cUIListBox_getCurrentEntryData(((char*)widget)) != 0);
            if (cBENewPlayerInterface_getUseDualShock(iface, 1)) {
                vibratePad(1, 10.0f, 10.0f);
                mTimer[1] = 0x3C;
                mVibrateOn |= 2;
            } else {
                vibratePad(1, 0.0f, 0.0f);
            }
        } else if (Is_0018CA10(widget->mHashName, str_3lb)) {
            cBENewPlayerInterface_setControllerMapping(iface, 0, cUIListBox_getCurrentEntryData(((char*)widget)));
            displayPadConfig(cUIListBox_getCurrentEntryData(((char*)widget)) == 0);
        } else if (Is_0018CA10(widget->mHashName, str_4lb)) {
            cBENewPlayerInterface_setControllerMapping(iface, 1, cUIListBox_getCurrentEntryData(((char*)widget)));
            displayPadConfig(cUIListBox_getCurrentEntryData(((char*)widget)) == 0);
        }
        cFEStateOptions_controllerChangedFlag = 1;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onWidgetMenu);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewPlayerInterface_getControllerMapping(void* player, int which);
// cFEStateOptionsController_displayPadConfig returns void; declaring it int ($v0 set by the call) reproduces the original argument scheduling.
extern "C" int cFEStateOptionsController_displayPadConfig_CCE0(void* self, int on) __asm__("cFEStateOptionsController_displayPadConfig");

/**
 * Filters menu keys on the controller options screen; accepting a button-layout row shows that pad's layout picture.
 *
 * kONMISC gives 0x100 and kONNEXT gives 0. kSCROLLCHANGE on menu item 2 or 3 (the menu's mScrollItemCurrent, +0x95)
 * calls cFEStateOptionsController_displayPadConfig with whether pad 0 or pad 1 uses layout 0
 * (cBENewPlayerInterface_getControllerMapping) and gives 0x101; it changes no setting. Every other key, and
 * kSCROLLCHANGE on other items, gives 0x101.
 *
 * @param menu  the menu; its mScrollItemCurrent (+0x95) is the highlighted item
 * @param key  menu event code
 * @return 0x100, 0 or 0x101 (cUIMenu reply codes)
 */
int cFEStateOptionsController::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
    switch (key) {
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kSCROLLCHANGE: {
        int which;
        switch (menu->mScrollItemCurrent) {
        case 2:
            which = 0;
            break;
        case 3:
            which = 1;
            break;
        default:
            return 257;
        }
        cFEStateOptionsController_displayPadConfig_CCE0(this, cBENewPlayerInterface_getControllerMapping(player,
                which) == 0);
        return 257;
    }
    case cUIMenu::kONNEXT:
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onWidgetPair);
#ifdef SKIP_ASM
/**
 * Returns 0x100 for any nonzero pair event on the controller options screen, and 0 for event 0.
 *
 * @param pair  the pair widget (unused)
 * @param event  pair event code
 * @return 0x100 when @p event is nonzero, else 0
 */
int cFEStateOptionsController::onWidgetPair(cUIPair* pair, unsigned int event)
{
    return event ? 0x100 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_updateWidget);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewPlayerInterface_getUseDualShock(void* iface, int a1);
extern "C" int cBENewPlayerInterface_getControllerMapping(void* iface, int a1);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern "C" void cFEStateOptionsController_displayPadConfig(cFEStateOptionsController* self, int on);
extern char str_1lb[];
extern char str_2lb[];
extern char str_3lb[];
extern char str_4lb[];

/**
 * Sets the controller options lists from the current player settings.
 *
 * On mpScreen (+0x40), "1lb" and "2lb" get pad 0's and pad 1's vibration flag (cBENewPlayerInterface_getUseDualShock), "3lb" and "4lb" their
 * button layout (cBENewPlayerInterface_getControllerMapping on cBE interface 1); each list selects the entry whose data
 * matches (cUIListBox_getEntryByData, cUIListBox_setCurrentEntryByIndex). With "3lb" present it also shows pad 0's
 * layout picture (cFEStateOptionsController_displayPadConfig with layout == 0). Missing lists are skipped.
 *
 * Likely bug: the result of cUIListBox_getEntryByData is not checked, so a value no entry matches selects an
 * uninitialised index.
 */
void cFEStateOptionsController::updateWidget()
{
    void* np = cBE_getInterface_Fv(cBE_getBE(), 1);
    unsigned char vals[4];
    void* listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_1lb));
    if (listBox != 0) {
        cUIListBox_getEntryByData(listBox, cBENewPlayerInterface_getUseDualShock(np, 0), &vals[0]);
        cUIListBox_setCurrentEntryByIndex(listBox, vals[0]);
    }
    listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_2lb));
    if (listBox != 0) {
        cUIListBox_getEntryByData(listBox, cBENewPlayerInterface_getUseDualShock(np, 1), &vals[1]);
        cUIListBox_setCurrentEntryByIndex(listBox, vals[1]);
    }
    listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_3lb));
    if (listBox != 0) {
        cUIListBox_getEntryByData(listBox, cBENewPlayerInterface_getControllerMapping(np, 0), &vals[2]);
        cUIListBox_setCurrentEntryByIndex(listBox, vals[2]);
        displayPadConfig(cBENewPlayerInterface_getControllerMapping(np, 0) == 0);
    }
    listBox = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_4lb));
    if (listBox != 0) {
        cUIListBox_getEntryByData(listBox, cBENewPlayerInterface_getControllerMapping(np, 1), &vals[3]);
        cUIListBox_setCurrentEntryByIndex(listBox, vals[3]);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_displayPadConfig);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char* cFEStateOptionsController_defaultPadPicName;
extern char* cFEStateOptionsController_proPadPicName;
extern char str_default_text[];
extern char str_pro_text[];

/**
 * Shows the default or the pro button-layout picture and caption on the controller options screen.
 *
 * With @p on set it shows "CtrlPS2_default" (cFEStateOptionsController_defaultPadPicName) and "default_text" and hides "CtrlPS2_pro" (cFEStateOptionsController_proPadPicName) and
 * "pro_text"; with @p on clear it does the reverse. Each object is found on mpScreen (+0x40) and changed through its
 * virtual slot 9 (setVisible); missing ones are skipped.
 *
 * @param on  nonzero for the default layout, zero for the pro layout
 */
void cFEStateOptionsController::displayPadConfig(int on)
{
    cUIThing* defaultPicture = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(cFEStateOptionsController_defaultPadPicName));
    if (defaultPicture != 0) {
        defaultPicture->setVisible(on);
    }
    cUIThing* proPicture = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(cFEStateOptionsController_proPadPicName));
    if (proPicture != 0) {
        proPicture->setVisible(on ^ 1);
    }
    cUIThing* defaultText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_default_text));
    if (defaultText != 0) {
        defaultText->setVisible(on);
    }
    cUIThing* proText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_pro_text));
    if (proText != 0) {
        proText->setVisible(on ^ 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_onUpdate);
#ifdef SKIP_ASM
extern "C" void* cUIState_onUpdate(void* self);
extern "C" void cFEStateOptionsController_vibratePad(cFEStateOptionsController* self, int idx, float x, float y);

/**
 * Runs the base cUIState_onUpdate() and counts down each pad's test vibration, stopping it when its timer runs out.
 *
 * For pad 0 (bit 0 of +0x50, timer +0x48) and pad 1 (bit 1, timer +0x4C): while the bit is set the timer drops by one
 * per update; once it reaches 0 the bit is cleared and cFEStateOptionsController_vibratePad(self, pad, 0, 0) sets the pad's motor levels to 0.
 * cFEStateOptionsController_onWidgetEvent starts the timers at 60.
 */
void cFEStateOptionsController::onUpdate()
{
    cUIState_onUpdate(this);
    if ((unsigned char)mVibrateOn & 1) {
        if (mTimer[0] > 0) {
            mTimer[0] -= 1;
        } else {
            mTimer[0] = 0;
            mVibrateOn &= ~1;
            vibratePad(0, 0.0f, 0.0f);
        }
    }
    if ((unsigned char)mVibrateOn & 2) {
        if (mTimer[1] > 0) {
            mTimer[1] -= 1;
        } else {
            mTimer[1] = 0;
            mVibrateOn &= ~2;
            vibratePad(1, 0.0f, 0.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsController_vibratePad);
#ifdef SKIP_ASM
extern cPadCache* PadCache;

/**
 * Rumbles a controller pad with two motor strengths derived from @p x and @p y.
 *
 * Scales @p x to x' = max(0, x * 0.91333 - 18.5185) and @p y by 0.99167, then looks up pad @p idx (as a signed char)
 * in PadCache's device table (PadDevices). When the device has 2 actuators (numActuators), sets motor 0 to the
 * largest of 0, (y - 0.5) * 0.01 and (x' - 2) / 972.22, and motor 1 to the largest of 0, (y - 70) * 0.00625 and
 * (x' - 100) / 5000 (setActuator). Callers: cFEStateOptionsController_onCreateScreen and _onDestroyScreen,
 * cFEStateOptionsController_onPopupEvent, cFEStateOptionsController_onWidgetEvent,
 * cFEStateOptionsController_onUpdate; fepopupmisc's vibratePad is the same body without the state argument.
 * Likely bug: with no PadCache the device stays 0 and numActuators() is still called through it.
 *
 * @param idx  the pad index
 * @param x  first strength input (feeds both motors' second terms)
 * @param y  second strength input (feeds both motors' first terms)
 */
void cFEStateOptionsController::vibratePad(int idx, float x, float y)
{
    signed char i = idx;
    float scaledX = x * 0.9133333563804626f - 18.518518447875977f;
    float clampedX = 0.0f;
    if (scaledX >= 0.0f) {
        clampedX = scaledX;
    }
    y = y * 0.9916666746139526f;
    cPadDevice* rumbleDevice = 0;
    if (PadCache != 0) {
        rumbleDevice = PadCache->PadDevices[i];
    }
    if (rumbleDevice->numActuators() == cPadDevice::kDualShockActuators) {
        rumbleDevice->setActuator(
            0, MaxOf(MaxOf((y - 0.5f) * 0.009999999776482582f, (clampedX - 2.0f) / 972.2222290039062f), 0.0f));
        rumbleDevice->setActuator(
            1, MaxOf(MaxOf((y - 70.0f) * 0.0062500000931322575f, (clampedX - 100.0f) / 5000.0f), 0.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_cFEStateOptionsSaveLoad1);
#ifdef SKIP_ASM
/**
 * Constructs the save/load options state on the engine the caller passes.
 *
 * Runs the cUIState constructor (cUIState_cUIState) with @p engine, sets the state id (+0xC) to 0x20, installs
 * cFEStateOptionsSaveLoad_vtbl and clears the byte at +0x48. The front end's next-state choosers
 * (cFECustom_getNextState, cFECustom_getPrevState) allocate it as "cFEStateOptionsSaveLoad" (76 bytes).
 *
 * @param engine  the UI engine
 */
cFEStateOptionsSaveLoad::cFEStateOptionsSaveLoad(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 0x20;
    mSaveLoadCurrentCtrl = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_25saveload[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);

/**
 * Creates the save/load menu screen ("25saveload") and shows its first frame.
 */
void cFEStateOptionsSaveLoad::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_25saveload), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_1saveoptions[];
extern char str_2loadoptions[];
extern char str_3loadreplay[];
extern char str_4new_game[];
extern char str_3[];
extern char str_2[];

static inline int IsHash_D2E8(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Tags each save/load menu entry with the action it starts.
 *
 * Misc data (+0x18): "1saveoptions" 0, "2loadoptions" 2, "3loadreplay" 1, "4new game" 3, "3" 0x300, "2"
 * 0x200.
 *
 * @param widget  the widget being created; matched by its hash name (+0x38)
 */
void cFEStateOptionsSaveLoad::onWidgetCreate(cUIThing* widget)
{
    if (IsHash_D2E8(widget->mHashName, str_1saveoptions)) {
        widget->mMiscData = 0;
    } else if (IsHash_D2E8(widget->mHashName, str_2loadoptions)) {
        widget->mMiscData = 2;
    } else if (IsHash_D2E8(widget->mHashName, str_3loadreplay)) {
        widget->mMiscData = 1;
    } else if (IsHash_D2E8(widget->mHashName, str_4new_game)) {
        widget->mMiscData = 3;
    } else if (IsHash_D2E8(widget->mHashName, str_3)) {
        widget->mMiscData = 0x300;
    } else if (IsHash_D2E8(widget->mHashName, str_2)) {
        widget->mMiscData = 0x200;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_onPreRender2D);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void DisableTextWidget(void* obj);
extern int gInLodge;
extern char str_3loadreplay[];
extern char str_4new_game[];

/**
 * Applies DisableTextWidget to the load-replay and new-game entries while gInLodge is set.
 *
 * DisableTextWidget and gInLodge are not identified (probably greys the two entries out).
 */
void cFEStateOptionsSaveLoad::onPreRender2D()
{
    if (gInLodge != 0) {
        void* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_3loadreplay));
        if (obj != 0) {
            DisableTextWidget(obj);
        }
        obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_4new_game));
        if (obj != 0) {
            DisableTextWidget(obj);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Filters menu keys on the save/load menu.
 *
 * Keys 8 and 9 give 0x100; every other key gives 0x101.
 *
 * @param menu  the menu (unused)
 * @param key  menu key/event code
 * @return 0x100 for keys 8 and 9, else 0x101
 */
// Key filter: keys 8 and 9 return 0x100, every other key 0x101.
int cFEStateOptionsSaveLoad::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_onPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cUIStateStack_pop(void* list, int a1);
extern "C" void cUIStateStack_push(void* list, void* item);
extern "C" void cBENewPlayerInterface_setPlayerName(void* self, int a1, const char* name);
extern "C" void cBE_newProfile(void* self, int c);
extern "C" cFERider* cFERiderManager_getHuman1(void* self, int a1);
struct cUIScreen;
int cUIScreen_getFrameByLabel(cUIScreen* self, int label) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");
extern char str_empty_d[];
extern char str_TransitionOut[];



/**
 * Handles the new-game confirmation popup on the save/load menu.
 *
 * kONSCREENPOPUPOPTION0 and kONSCREENPOPUPOPTION1 store the answer (1 or 0) in the popup's misc data (+0x18) and pop
 * the state stack. kONPOPUPDESTROY with a yes answer resets the player for the user (+0x44, at least 0) through
 * back-end interface 1 (cBENewPlayerInterface_setPlayerName with an empty name, then slot 1) and cBE_newProfile,
 * re-inits both front-end riders (cFERider_init), pushes the state from the custom interface's slot 4 for (1 << +0x48)
 * | 0x100 and plays "TransitionOut".
 *
 * @param widget  the popup state (its misc data at +0x18 holds the answer)
 * @param event  popup event code (0xF, 0x10, 0x15 or 0x16)
 */
void cFEStateOptionsSaveLoad::onPopupEvent(cUIState* widget, unsigned int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        widget->miMiscData = 1;
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        widget->miMiscData = 0;
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
        break;
    case cUIState::kONPOPUPCREATE:
        break;
    case cUIState::kONPOPUPDESTROY: {
        if (widget->miMiscData == 0) {
            break;
        }
        int sel = mUserNum;
        if (sel < 0) {
            sel = 0;
        }
        cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
        cBENewPlayerInterface_setPlayerName(iface, sel, str_empty_d);
        iface->submit();
        cBE_newProfile(cBE_getBE(), sel);
        cFERider* feRider = cFERiderManager_getHuman1(&SSXApp->RealFE->mRiderManager, 0);
        feRider->purge();
        feRider->init(0, 4, 0);
        feRider = cFERiderManager_getHuman1(&SSXApp->RealFE->mRiderManager, 1);
        feRider->purge();
        feRider->init(1, 0, 0);
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* x = obj->getNextState((cUIState*)this, (1 << mSaveLoadCurrentCtrl) | 0x100);
        if (x != 0) {
            cUIStateStack_push(&mpEngine->mStateStack, x);
        }
        int frame = cUIScreen_getFrameByLabel(mpScreen, GetHashValue32(str_TransitionOut));
        if (frame != cUIScreen::kNoFrame) {
            cUIScreen_playFrame(mpScreen, frame, 1);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsSaveLoad_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc bound as operator new so gcc treats it as malloc-like.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cUIStateStack_push(void* list, void* item);
extern "C" void* cFEPopupConfirm_cFEPopupConfirm(void* self, void* engine, void* owner, unsigned short* text, int a4, int a5, int a6, int a7, int a8);
extern char str_kT_HELPCreateNewFilePrompt[];
extern char str_cFEPopupConfirm[];




/**
 * Handles a select or back on the save/load menu.
 *
 * kONNEXT: reads the entry's action from its misc data (mMiscData) and then always stores 3 there. Action 3 (new
 * game) remembers the current controller (mCurrentCtrl into mSaveLoadCurrentCtrl) and pushes a cFEPopupConfirm with
 * kT_HELPCreateNewFilePrompt (default button 1, miMiscData 0); other actions (above 3 with the controller bit added)
 * push the state that the engine's custom interface (mpCustom) getNextState (virtual slot 4) returns. kONPREV pushes
 * the state from the engine's custom interface getPrevState (virtual slot 5). A null widget is ignored.
 *
 * @param widget  the selected widget
 * @param event  UI event code (kONNEXT or kONPREV are handled)
 */
void cFEStateOptionsSaveLoad::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (((char*)widget) == 0) {
        return;
    }
    switch (event) {
    case cUIState::kONNEXT: {
        unsigned int widgetId = (unsigned int)widget->mMiscData;
        widget->mMiscData = 3;
        if (widgetId == 3) {
            mSaveLoadCurrentCtrl = mCurrentCtrl;
            cFELocale* mgr = SSXApp->FELocale;
#if RETAIL_VTABLES
            sVEntry<unsigned short*(void*, int)>* vt = (sVEntry<unsigned short*(void*, int)>*)VPTR_OF(cUILocaleInterface, mgr);
            unsigned short* text = vt[4].fn(vthis(mgr, vt[4]), GetHashValue32(str_kT_HELPCreateNewFilePrompt));
#else
            unsigned short* text = mgr->getStringByHash(GetHashValue32(str_kT_HELPCreateNewFilePrompt));
#endif /* RETAIL_VTABLES */
            char* mem = (char*)operator new(3068, str_cFEPopupConfirm, 0x100, 0);
#if RETAIL_VTABLES
            cFEPopupConfirm* confirmPopup = (cFEPopupConfirm*)cFEPopupConfirm_cFEPopupConfirm(
                mem, mpEngine, ((char*)this), text, 0, 0, 0, 0, 0);
#else
            cFEPopupConfirm* confirmPopup = new (mem) cFEPopupConfirm(mpEngine, this, text, 0, 0, 0, 0, 0);
#endif /* RETAIL_VTABLES */
            confirmPopup->setDefaultButton(1);
            confirmPopup->miMiscData = 0;
            cUIStateStack_pushPopup(&mpEngine->mStateStack, confirmPopup);
        } else {
            if (widgetId > 3) {
                widgetId |= 1 << mCurrentCtrl;
            }
            cUICustomInterface* obj = mpEngine->mpCustom;
            void* nextState = obj->getNextState((cUIState*)this, widgetId);
            if (nextState != 0) {
                cUIStateStack_push(&mpEngine->mStateStack, nextState);
            }
        }
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, widget->mMiscData);
        if (nextState != 0) {
            cUIStateStack_push(&mpEngine->mStateStack, nextState);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_cFEStateOptionsDeviceSelect1);
#ifdef SKIP_ASM
extern "C" void* cSSXApp_getMCManager(void* app);

/**
 * Constructs the memory-card device select state (state id 33) for a load or a save.
 *
 * Runs cFEMemCard's constructor cFEMemCard_cFEMemCard2 with @p engine and @p cardMode, then stores @p isSave in
 * mIsSaveScreen and @p isOnline in mbOnline, names the state 33 (mHashName) and clears mIsHidden (the hidden-buttons
 * flag) and mbChoseToSave. A load screen (@p isSave 0) also clears the card manager's mPollForFullCard.
 * cFECustom_getNextState creates it with (2, 1, 0), (1, 0, 0) or (2, 0, 0), and the quick-messages popup
 * (cFEStateNetQuickMessages_onSaveChangesPopupEvent) with (2, 1, 1).
 *
 * @param engine  the UI engine
 * @param cardMode  the memory-card screen type passed to cFEMemCard_cFEMemCard2 (kept at +0x1BC)
 * @param isSave  nonzero for a save screen
 * @param isOnline  nonzero when opened from the online front end (On Tour bOnline); cFEStateOptionsDeviceSelect_updateDone then picks next-state
 *            choice 2
 */
cFEStateOptionsDeviceSelect::cFEStateOptionsDeviceSelect(cUIEngine* engine, int cardMode, int isSave, int isOnline)
    : cFEMemCard(engine, cardMode)
{
    mbOnline = isOnline;
    mHashName = 33;
    mIsSaveScreen = isSave;
    mIsHidden = 0;
    mbChoseToSave = 0;
    if (isSave == 0) {
        ((cMCOverlayManager*)cSSXApp_getMCManager(SSXApp))->mPollForFullCard = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
struct cUIText;
extern "C" void cUIText_setUnicodeString(void* text, unsigned short* str);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_120MCselect[];
extern char str_btext3[];
extern char str_btext3a[];
extern char str_kT_TITLELoadReplay[];
extern char str_helprelay_ps2[];
extern char str_ps2sq[];
extern char str_btext5[];
extern char str_kT_TITLESaveOptions[];
extern char str_helpsave_ps2[];
extern char str_kT_TITLELoadOptions[];
extern char str_helpload_ps2[];
extern char str_title_Save_Load[];
extern char str_1percentage[];
extern char str_Memory_card_text[];
extern char str_kT_MEMEmpty[];
extern char str_pct_dmemory_card[];
extern char str_pct_d_b[];
extern char str_empty_d[];

extern tARGB gStaticColour;

struct sVE_DD60 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

static inline cUIText* getObj_DD60(cUIState* self, char* name)
{
    return (cUIText*)cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

// Looks up a localized string by the hash of its name.
static inline unsigned short* getString_DD60(char* name)
{
    cFELocale* loc = SSXApp->FELocale;
#if RETAIL_VTABLES
    sVE_DD60* vt = (sVE_DD60*)VPTR_OF(cUILocaleInterface, loc);
    void* thisp = vthis(loc, vt[4]);
    return vt[4].fn(thisp, GetHashValue32(name));
#else
    return loc->getStringByHash(GetHashValue32(name));
#endif /* RETAIL_VTABLES */
}

/**
 * Creates the memory card selection screen ("120MCselect") and sets it up for its mode.
 *
 * The mode comes from mType (1: load replay) and mIsSaveScreen (nonzero: save options; else load options): it picks
 * the title (kT_TITLELoadReplay/SaveOptions/LoadOptions) and which button and help texts show. The four
 * "%dmemory card" slots get kT_MEMEmpty and their index; outside replay mode only slot 1 stays visible.
 */
void cFEStateOptionsDeviceSelect::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_120MCselect), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen == 0) {
        return;
    }
    cUIScreen_playFrame(screen, 0, 0);
    cUIText* uiObj;
    uiObj = getObj_DD60(this, str_btext3);
    uiObj->setVisible(0);
    uiObj = getObj_DD60(this, str_btext3a);
    uiObj->setVisible(0);
    unsigned short* title;
    if (mType == cFEMemCard::kTYPE_REPLAY) {
        title = getString_DD60(str_kT_TITLELoadReplay);
        uiObj = getObj_DD60(this, str_btext3a);
        uiObj->setVisible(1);
        uiObj = getObj_DD60(this, str_helprelay_ps2);
        getObj_DD60(this, str_ps2sq)->setVisible(0);
        uiObj->setVisible(1);
        uiObj = getObj_DD60(this, str_btext5);
        uiObj->setVisible(0);
    } else if (mIsSaveScreen != 0) {
        title = getString_DD60(str_kT_TITLESaveOptions);
        uiObj = getObj_DD60(this, str_btext3);
        uiObj->setVisible(1);
        uiObj = getObj_DD60(this, str_helpsave_ps2);
        uiObj->setVisible(1);
    } else {
        title = getString_DD60(str_kT_TITLELoadOptions);
        uiObj = getObj_DD60(this, str_btext3a);
        uiObj->setVisible(1);
        uiObj = getObj_DD60(this, str_helpload_ps2);
        getObj_DD60(this, str_ps2sq)->setVisible(0);
        uiObj->setVisible(1);
        uiObj = getObj_DD60(this, str_btext5);
        uiObj->setVisible(0);
    }
    cUIText_setUnicodeString(getObj_DD60(this, str_title_Save_Load), title);
    (getObj_DD60(this, str_1percentage))->setAsciiString(str_empty_d);
    (getObj_DD60(this, str_Memory_card_text))->setAsciiString(str_empty_d);
    unsigned short* slot = getString_DD60(str_kT_MEMEmpty);
    char buf[32];
    for (int i = 1; i < 5; i++) {
        sprintf(buf, str_pct_dmemory_card, i);
        uiObj = getObj_DD60(this, buf);
        uiObj->mMiscData = i - 1;
        cUIText_setUnicodeString(uiObj, slot);
        uiObj->mStaticColour = gStaticColour;
        uiObj->setUseStaticColour(1);
        if (mType != cFEMemCard::kTYPE_REPLAY && i >= 2) {
            uiObj->setStatic(1);
            uiObj->setVisible(0);
            sprintf(buf, str_pct_d_b, i);
            uiObj = getObj_DD60(this, buf);
            uiObj->setVisible(0);
            uiObj->setAsciiString(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void* cSSXApp_getMCManager(void* app);

/**
 * Answers the device select menu's events: refuses accepting on an unusable memory card.
 *
 * kONNEXT and kONOPTION give 0x100 when the selected device (the card manager's mSelectedDevice) fails the memory
 * card's slot-54 check (mpMemCard vtable, cPS2MemCard_IsActionable for a cPS2MemCard); kONMISC always gives 0x100;
 * everything else gives 0x101. The extra event-8 test on a save screen (+0x22C) returns 0x101 early for a usable card,
 * the same result as falling through. Fills slot +0xA4 (onWidgetMenu) of cFEStateOptionsDeviceSelect_vtbl.
 *
 * @param widget  the menu that sent the event (unused)
 * @param msg  the menu event
 * @return 0x100 to refuse the event, 0x101 to allow it
 */
int cFEStateOptionsDeviceSelect::onWidgetMenu(cUIMenu* widget, unsigned int msg, unsigned int)
{
    cMCOverlayManager* app = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
    switch (msg) {
    case cUIMenu::kONOPTION:
        if (mIsSaveScreen != 0 && app->mpMemCard->IsActionable(app->mSelectedDevice) != 0) {
            return 257;
        }
    case cUIMenu::kONNEXT:
        if (app->mpMemCard->IsActionable(app->mSelectedDevice) == 0) {
            return 0x100;
        }
        break;
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cSSXApp_getMCManager(void* app);
extern "C" void cMCOverlayManager_writeSetFileType(void* app, int a1, int a2);
extern "C" void cMCOverlayManager_readSetFileType(void* app, int a1);
extern "C" void cMCOverlayManager_SetAction(void* app, int a1);


/**
 * Handles the device select screen's widget events: accepting a save slot, backing out and the event-7 action.
 *
 * kONNEXT (a slot widget): does nothing without a widget or while busy (mIsProcessing); sets mbChoseToSave, then acts
 * only when the display state mScreenStatus is 3 and the main button is active (mMainButtonActive). It takes the slot
 * from the widget (mMiscData) into mSlot and the card manager's mFileCursor. In mode 2 on a save screen
 * (mIsSaveScreen) it starts a save of file type 2 (cMCOverlayManager_writeSetFileType with profile -1), sets
 * mIsSavePressed, busy and state 3 and calls displayStatusPopup (virtual slot 47: the status popup with the
 * manager's message). Otherwise a slot holding a file (cPS2MemCard_HasFileName through mpMemCard) starts a load
 * (cMCOverlayManager_readSetFileType, file type 0 in mode 1, else 2) and calls confirmLoad (slot 44); an empty slot
 * calls displayStatusPopup.
 *
 * kONPREV (back): clears mbChoseToSave; unless busy is 1 or state is already kDONE, sets mIsCancelPressed, resets the
 * manager (cMCOverlayManager_SetState, state 0) when state is kSTART, kCHECKING or kSKIP, and sets state kDONE.
 *
 * kONOPTION: on a save screen, not busy and not in state kDONE, with the selected device passing the card's slot-54
 * check (cPS2MemCard_IsActionable), takes the widget's slot as for kONNEXT; in state kCHECKING with a file in that slot
 * it sets busy and state kDELETING, cMCOverlayManager_SetAction(0) and the manager state 0x18.
 *
 * @param widget  the widget that sent the event (its mMiscData is the slot index)
 * @param event  the widget event
 */
void cFEStateOptionsDeviceSelect::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    cMCOverlayManager* app = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
    switch (event) {
    case cUIState::kONNEXT: {
        if (((char*)widget) == 0)
            return;
        if (mIsProcessing != 0)
            return;
        mbChoseToSave = 1;
        int st = mScreenStatus;
        if (st != cFEMemCard::kDISPLAY_ON)
            return;
        if (mMainButtonActive == 0)
            return;
        int pickedSlot = widget->mMiscData;
        mSlot = pickedSlot;
        app->mFileCursor = pickedSlot;
        if (mType == cFEMemCard::kTYPE_GAMEOPTIONS && mIsSaveScreen != 0) {
            cMCOverlayManager_writeSetFileType(app, 2, -1);
            mIsSavePressed = 1;
            mIsProcessing = 1;
            mState = st;
            displayStatusPopup();
        } else if (mType == cFEMemCard::kTYPE_REPLAY) {
            if (app->mpMemCard->HasFileName(mSlot)) {
                cMCOverlayManager_readSetFileType(app, 0);
                confirmLoad();
            } else {
                displayStatusPopup();
            }
        } else {
            if (app->mpMemCard->HasFileName(mSlot)) {
                cMCOverlayManager_readSetFileType(app, 2);
                confirmLoad();
            } else {
                displayStatusPopup();
            }
        }
        break;
    }
    case cUIState::kONPREV: {
        mbChoseToSave = 0;
        cMCOverlayManager* mcManager = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        if (mIsProcessing == true)
            return;
        int currentState = mState;
        if (currentState == cFEMemCard::kDONE)
            return;
        mIsCancelPressed = 1;
        if (currentState == cFEMemCard::kSTART || currentState == cFEMemCard::kSKIP
            || currentState == cFEMemCard::kCHECKING) {
            mcManager->SetState(0);
        }
        mState = cFEMemCard::kDONE;
        break;
    }
    case cUIState::kONOPTION: {
        if (mIsProcessing == true)
            return;
        if (mState == cFEMemCard::kDONE)
            return;
        if (mIsSaveScreen == 0)
            return;
        cMCOverlayManager* mcManager = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
        if (mcManager->mpMemCard->IsActionable(mcManager->mSelectedDevice) == 0)
            return;
        int pickedSlot = widget->mMiscData;
        mSlot = pickedSlot;
        mcManager->mFileCursor = pickedSlot;
        int currentState = mState;
        if (currentState != cFEMemCard::kCHECKING)
            return;
        if (mcManager->mpMemCard->HasFileName(mSlot)) {
            mIsProcessing = currentState;
            mState = cFEMemCard::kDELETING;
            cMCOverlayManager_SetAction(mcManager, 0);
            mcManager->SetState(0x18);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_hideActionButtons);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_ps2x[];
extern char str_btext3[];
extern char str_btext3a[];
extern char str_btext5[];
extern char str_ps2sq[];

/**
 * Shows or hides the device select screen's action buttons.
 *
 * Does nothing when mIsHidden already equals @p on. Otherwise sets "ps2x" visible when @p on is 0 and hidden when 1,
 * and likewise "btext3", "btext5" and "ps2sq" on a save screen (mIsSaveScreen) or "btext3a" otherwise
 * (cUIThing_setVisible), then stores @p on in mIsHidden. Fills slot +0x12C of cFEStateOptionsDeviceSelect_vtbl, the
 * slot of cFEMemCard_hideActionButtons in the memory-card base vtable.
 *
 * @param on  true to hide the buttons, false to show them
 */
void cFEStateOptionsDeviceSelect::hideActionButtons(bool on)
{
    if (mIsHidden == on)
        return;
    int off = on ^ 1;
    cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2x))->setVisible(off);
    if (mIsSaveScreen != 0) {
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_btext3))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_btext5))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2sq))->setVisible(off);
    } else {
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_btext3a))->setVisible(off);
    }
    mIsHidden = on;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_hideDeleteButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_btext5[];
extern char str_ps2sq[];
/**
 * Shows or hides the device select screen's delete button.
 *
 * On a save screen (+0x22C) sets "btext5" and "ps2sq" visible when @p on is false (cUIThing_setVisible); always stores !@p on in +0x220 (the delete-button-active flag that event 8 of the profile menu
 * tests). Fills slot +0x134 of cFEStateOptionsDeviceSelect_vtbl (cFEMemCard_hideDeleteButton's slot).
 *
 * @param on  true to hide the button
 */
void cFEStateOptionsDeviceSelect::hideDeleteButton(bool on)
{
    if (mIsSaveScreen != 0) {
        int off = !on;
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_btext5))->setVisible(off);
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2sq))->setVisible(off);
    }
    mDeleteButtonActive = !on;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_hideMainButton);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern char str_btext3[];
extern char str_btext3a[];
extern char str_ps2x[];

/**
 * Shows or hides the device select screen's main (accept) button.
 *
 * On a save screen (mIsSaveScreen) shows "btext3" and "ps2x" only when @p saveBlocked is false; otherwise shows
 * "btext3a" and "ps2x" only when @p loadBlocked is false. The shown state is also stored in mMainButtonActive, which
 * event 5 of cFEStateOptionsDeviceSelect_onWidgetEvent requires. Fills slot +0x13C of
 * cFEStateOptionsDeviceSelect_vtbl (cFEMemCard_hideMainButton's slot).
 *
 * @param loadBlocked  true to hide the button on a load screen
 * @param saveBlocked  true to hide the button on a save screen
 */
void cFEStateOptionsDeviceSelect::hideMainButton(bool loadBlocked, bool saveBlocked)
{
    cUIThing* xButton = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2x));
    if (mIsSaveScreen != 0) {
        int showButton = !saveBlocked;
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_btext3))->setVisible(showButton);
        mMainButtonActive = showButton;
        xButton->setVisible(showButton);
    } else {
        int showButton = !loadBlocked;
        cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_btext3a))->setVisible(showButton);
        mMainButtonActive = showButton;
        xButton->setVisible(showButton);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_updateDone);
#ifdef SKIP_ASM
extern "C" void cUIStateStack_pushCheck(void* list, void* item);


/**
 * Leaves the device select screen once its card work is done, pushing the state chosen for the outcome.
 *
 * Runs once: unless +0x1AC is already set it computes a choice, 1 when the mode (+0x1BC) is 1, forced to 0 when +0x1E4
 * (set by backing out) is set or +0x1B4 is clear, and 2 when the screen was opened online (+0x230). It asks the engine
 * owner (the first word of the engine at +0x10) for the next state through its vtable slot 5 (cFECustom_getPrevState in
 * cFECustom_vtbl) with this state and the choice, and pushes the result on the engine's state stack (+0x18) with
 * cUIStateStack_pushCheck. Sets +0x1AC afterwards. Fills slot +0x10C (cFEMemCard_updateDone's slot).
 */
void cFEStateOptionsDeviceSelect::updateDone()
{
    if (mIsDone == 0) {
        int mode = mType == cFEMemCard::kTYPE_REPLAY;
        if (mIsCancelPressed == true) {
            mode = 0;
        }
        if (mIsLoadDoneOK == 0) {
            mode = 0;
        }
        if (mbOnline != 0) {
            mode = 2;
        }
        cUICustomInterface* obj = (cUICustomInterface*)((void*)mpEngine->mpCustom);
        void* nextState = obj->getPrevState((cUIState*)this, mode);
        if (nextState != 0) {
            cUIStateStack_pushCheck(&mpEngine->mStateStack, nextState);
        }
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", cFEStateOptionsDeviceSelect_displayStatus);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void* cSSXApp_getMCManager(void* app);
extern "C" void cMCOverlayManager_GetDeviceDisplayString(void* mgr, int dev, unsigned short* buf, int n);
extern "C" void cUIText_setUnicodeStringWrap(void* text, unsigned short* str);
extern "C" void cUIText_setUnicodeString(void* text, unsigned short* str);
extern "C" void cFEMemCard_callbackDisplayNoCards();
extern "C" int cFEMemCard_checkNextAvailableDevice(void* self, void* app, int dev, int a3);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_1percentage[];
extern char str_Memory_card_text[];
extern char str_pct_dmemory_card[];
extern char str_arrow_left[];
extern char str_arrow_right[];

// Virtual calls on the manager's memory card (cMCOverlayManager::mpMemCard, a cMemCard), slot n: 14 GetTitleString,
// 54 IsActionable, 55 IsFormatted, 66 IsFileSlotDisabled, 67 HasFileName. Written as real cMemCard calls, each one
// moves an instruction in cFEStateOptionsDeviceSelect_displayStatus's loop setup, so its loop keeps these entry calls.
#if RETAIL_VTABLES
#define DEVS_18E510(mc, n, a, b) ((*(sVEntry<void(void*, int, unsigned short*)>**)(mc)->mpMemCard)[n].fn( \
    vthis((mc)->mpMemCard, (*(sVEntry<void(void*, int, unsigned short*)>**)(mc)->mpMemCard)[n]), a, b))
#define DEV0_18E510(mc, n) ((*(sVEntry<int(void*)>**)(mc)->mpMemCard)[n].fn( \
    vthis((mc)->mpMemCard, (*(sVEntry<int(void*)>**)(mc)->mpMemCard)[n])))
#define DEVI_18E510(mc, n, a) ((*(sVEntry<int(void*, int)>**)(mc)->mpMemCard)[n].fn( \
    vthis((mc)->mpMemCard, (*(sVEntry<int(void*, int)>**)(mc)->mpMemCard)[n]), a))
#else
// The host names each slot's cMemCard method (DEV_<slot>_18E510).
#define DEVS_18E510(mc, n, a, b) DEV_##n##_18E510(mc, a, b)
#define DEV0_18E510(mc, n) DEV_##n##_18E510(mc)
#define DEVI_18E510(mc, n, a) DEV_##n##_18E510(mc, a)
#define DEV_14_18E510(mc, a, b) (mc)->mpMemCard->GetTitleString(a, b)
#define DEV_54_18E510(mc, a) (mc)->mpMemCard->IsActionable(a)
#define DEV_55_18E510(mc) (mc)->mpMemCard->IsFormatted()
#define DEV_66_18E510(mc, a) (mc)->mpMemCard->IsFileSlotDisabled(a)
#define DEV_67_18E510(mc, a) (mc)->mpMemCard->HasFileName(a)
#endif /* RETAIL_VTABLES */


/**
 * Refreshes the device select screen's memory-card panel: the device label, the slot entries and the device arrows.
 *
 * When this state's vtable slot 42 (cFEMemCard_displayFileOK) passes: with no card found (mpMemCard slot 53,
 * cPS2MemCard_IsAvailable1) it shows the no-cards message (cFEMemCard_callbackDisplayNoCards), otherwise it switches
 * the display state to 3 (slot 35, cFEMemCard_triggerDisplayState) unless mScreenStatus is 3 already. If slot 42
 * still passes it highlights a menu entry (slot 43, cFEMemCard_setMenuHighlight), puts the label of the card
 * manager's mSelectedDevice (cMCOverlayManager_GetDeviceDisplayString) in "Memory card text", stores that device in
 * mLastSelectedDevice and hides "1percentage".
 *
 * Then for entries 1 to 4 (only entry 1 unless mType is 1) it sets the "%dmemory card" text to the card's title
 * string for file slot i - 1 (mpMemCard slot 14, cPS2MemCard_GetTitleString) and makes the entry selectable
 * (setStatic(0) and slot 25, cUIText_setUseStaticColour(0)) or static (both 1): an empty, enabled slot on a usable
 * card (slots 67 and 66 false, slot 55 true) is static in mType 1, and on a save screen (mIsSaveScreen) only the
 * first one is selectable; any other slot is selectable when the selected device passes slot 54 and the slot is not
 * disabled. The "arrow left" and "arrow right" widgets are shown when cFEMemCard_checkNextAvailableDevice finds a
 * device that way. Whenever mScreenStatus is not 3, the shown entries get setUseStaticColour(0) and setStatic(1).
 * Fills slot +0xD4 of cFEStateOptionsDeviceSelect_vtbl (cFEMemCard_displayStatus's slot).
 * On Tour: cOVState_SAVEOPTIONS::displayStatus (ovstatereplay.cpp).
 */
void cFEStateOptionsDeviceSelect::displayStatus()
{
    cMCOverlayManager* pMC = (cMCOverlayManager*)cSSXApp_getMCManager(SSXApp);
    unsigned short ustrDisplay[800];
    if (displayFileOK()) {
        if (pMC->mpMemCard->IsAvailable1() == 0) {
            cFEMemCard_callbackDisplayNoCards();
        } else if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
            triggerDisplayState(3);
        }
    }
    if (displayFileOK()) {
        unsigned short text[40];
        cUIText* pText;
        int bIsNewSet;
        setMenuHighlight();
        cMCOverlayManager_GetDeviceDisplayString(pMC, pMC->mSelectedDevice, ustrDisplay, 800);
        cUIText_setUnicodeStringWrap(cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Memory_card_text)),
                ustrDisplay);
        mLastSelectedDevice = pMC->mSelectedDevice;
        pText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_1percentage));
        pText->setVisible(0);
        bIsNewSet = 0;
        for (int i = 1; i < 5 && (mType == cFEMemCard::kTYPE_REPLAY || i < 2); i++) {
            char strObj[60];
            sprintf(strObj, str_pct_dmemory_card, i);
            pText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(strObj));
            DEVS_18E510(pMC, 14, i - 1, text);
            cUIText_setUnicodeString(pText, text);
            if (DEVI_18E510(pMC, 67, i - 1) == 0 && DEVI_18E510(pMC, 66, i - 1) == 0
                && DEV0_18E510(pMC, 55) != 0) {
                if (mType == cFEMemCard::kTYPE_REPLAY) {
                    pText->setUseStaticColour(1);
                    pText->setStatic(1);
                } else if (bIsNewSet == 0 && mIsSaveScreen != 0) {
                    bIsNewSet = 1;
                    pText->setStatic(0);
                    pText->setUseStaticColour(0);
                } else {
                    pText->setUseStaticColour(1);
                    pText->setStatic(1);
                }
            } else if (DEVI_18E510(pMC, 54, pMC->mSelectedDevice) != 0) {
                if (DEVI_18E510(pMC, 66, i - 1) != 0) {
                    pText->setStatic(1);
                    pText->setUseStaticColour(1);
                } else {
                    pText->setStatic(0);
                    pText->setUseStaticColour(0);
                }
            } else {
                pText->setUseStaticColour(1);
                pText->setStatic(1);
            }
        }
        if (cFEMemCard_checkNextAvailableDevice(this, pMC, pMC->mSelectedDevice, 1) == cFEMemCard::kNoNextDevice) {
            ((cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_arrow_left)))->setVisible(0);
        } else {
            ((cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_arrow_left)))->setVisible(1);
        }
        if (cFEMemCard_checkNextAvailableDevice(this, pMC, pMC->mSelectedDevice, 0) == cFEMemCard::kNoNextDevice) {
            ((cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_arrow_right)))->setVisible(0);
        } else {
            ((cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_arrow_right)))->setVisible(1);
        }
    }
    if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
        for (int i = 1; i < 5 && (mType == cFEMemCard::kTYPE_REPLAY || i < 2); ) {
            char strObj[80];
            sprintf(strObj, str_pct_dmemory_card, i);
            i++;
            cUIText* pText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(strObj));
            pText->setUseStaticColour(0);
            pText->setStatic(1);
        }
    }
}
#endif


//100%
INCLUDE_ASM("fe/festateoptions", cFEStateProfileSelect_cFEStateProfileSelect1);
#ifdef SKIP_ASM
/**
 * Constructs the profile select state on the engine the caller passes.
 *
 * Runs the cUIState constructor (cUIState_cUIState) with @p engine, installs cFEStateProfileSelect_vtbl and sets the
 * state id (+0xC) to 8. No caller in the source references it.
 *
 * @param engine  the UI engine
 */
cFEStateProfileSelect::cFEStateProfileSelect(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 8;
}
#endif
