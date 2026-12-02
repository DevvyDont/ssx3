#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "util/locale.h"
#include "ai/ridermetrix.h"
#include "ui/uiicon.h"
#include "ui/uistate.h"
#include "bx/appman.h"
#include "main/loadscreens.h"
#include "ui/uithing.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "main/ssxapp.h"
#include "ui/uimenu.h"
#include "main/streampause.h"
#include "fe/festateprogressive.h"
#if !RETAIL_VTABLES
// Host build: the classes constructed and the game's tagged operator new (cMemMan_alloc) for the new-expressions
// below; the PS2 build calls the constructors by their C names.
#include "fe/festatememcard.h"
#include "ui/uiengine.h"
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadHintState_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern signed char cFELoadHintState_hintCounter;
extern char str_101QPMPHints[];
extern char str_kT_FEHINTTitlepct_d[];
extern char str_kT_FEHINTDESpct_d[];
extern char str_hint_title[];
extern char str_hint_body[];
extern char str_Bitmap0000_b[];

/**
 * Creates the loading-hint screen ("101QPMPHints") and fills it with the next hint and the loading image.
 *
 * Hints cycle through kT_FEHINTTitle%d / kT_FEHINTDES%d numbers 1-15, skipping 12 (counter cFELoadHintState_hintCounter). The
 * image comes from the load info at +0x48 (its word at +0x10) and goes on the "Bitmap0000" widget.
 */
void cFELoadHintState::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_101QPMPHints), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    int n = cFELoadHintState_hintCounter + 1;
    if (n == 12) {
        cFELoadHintState_hintCounter++;
        n = cFELoadHintState_hintCounter + 1;
    }
    char title[0x40];
    char body[0x40];
    sprintf(title, str_kT_FEHINTTitlepct_d, n);
    sprintf(body, str_kT_FEHINTDESpct_d, n);
    cFELoadHintState_hintCounter = (cFELoadHintState_hintCounter + 1) % 15;
    cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_hint_title));
    if (text != 0) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(title));
    }
    text = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_hint_body));
    if (text != 0) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(body));
    }
    cUIIcon* icon = (cUIIcon*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Bitmap0000_b));
    if (((char*)icon) != 0) {
        cFELoadScreen* loadInfo = mpParentModule;
        if (((char*)loadInfo) != 0) {
            int textureId = loadInfo->mTexID[0];
            if (textureId != 0) {
                icon->mTextureID = textureId;
                icon->mpTextureElem = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadHintState_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_pct[];
extern char str_pct_3dpct_pct[];
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" int sprintf2(char* buf, const char* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, char* text);

/**
 * Shows the loading percentage on the hint screen's "%" text widget.
 *
 * The value is the float at cAppMan_TheAppMan + 0x38, printed as "%3d%%"; it is probably the load progress.
 *
 * @return always 0
 */
bool cFELoadHintState::onGainTransition(int)
{
    char buf[200];
    void* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_pct));
    if (obj != 0) {
        sprintf2(buf, str_pct_3dpct_pct, (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        cUIText_setUnicodeString(obj, buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadHintState_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the load-hint state's onWidgetCreate has an empty body.
 */
void cFELoadHintState::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", _$_12cFELoadState);
#ifdef SKIP_ASM
extern "C" void* cUIState__cUIState(void* self) __asm__("_$_8cUIState");

/**
 * Destroys the front-end load state; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFELoadState::~cFELoadState()
{
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadState_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFELoadState_InitwidgetMultiP(void* self, int idx);
extern char str_103MPStat[];
extern char str_100QPStat[];

/**
 * Creates the loading screen with rider stats: "103MPStat" for both players online, else "100QPStat".
 *
 * The online check is the new-race game path (newRace.cGamePath == kGAMEPATH_MULTIPLAYER); the two-player screen is
 * filled with InitwidgetMultiP() for players 0 and 1.
 */
void cFELoadState::onCreateScreen()
{
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        void* engine = mpEngine;
        void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_103MPStat), 0);
        mpScreen = (cUIScreen*)screen;
        if (screen != 0) {
            cUIScreen_playFrame(screen, 0, 0);
            cFELoadState_InitwidgetMultiP(this, 0);
            cFELoadState_InitwidgetMultiP(this, 1);
        }
    } else {
        void* engine = mpEngine;
        void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_100QPStat), 0);
        mpScreen = (cUIScreen*)screen;
        if (screen != 0) {
            cUIScreen_playFrame(screen, 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadState_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_pct[];
extern char str_pct_3dpct_pct[];
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" int sprintf2(char* buf, const char* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, char* text);

/**
 * Shows the loading percentage on the stats loading screen's "%" text widget.
 *
 * Same as cFELoadHintState_onGainTransition(): the float at cAppMan_TheAppMan + 0x38 printed as "%3d%%".
 *
 * @return always 0
 */
bool cFELoadState::onGainTransition(int)
{
    char buf[200];
    void* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_pct));
    if (obj != 0) {
        sprintf2(buf, str_pct_3dpct_pct, (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        cUIText_setUnicodeString(obj, buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadState_onWidgetCreate);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cFELoadState_widgetCreateQP(cFELoadState* self, cUIThing* widget);

/**
 * Creates the load screen's quick-play widget, except on the online game path.
 *
 * Fetches back-end interface 0 (the result is unused), then calls cFELoadState_widgetCreateQP() unless the
 * race's game path (newRace.cGamePath) is kGAMEPATH_MULTIPLAYER, online.
 *
 * @param widget  the widget being created
 */
void cFELoadState::onWidgetCreate(cUIThing* widget)
{
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER) {
        widgetCreateQP(widget);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", _$_19cFELoadStateInLodge);
#ifdef SKIP_ASM
extern "C" void* cUIState__cUIState(void* self) __asm__("_$_8cUIState");

/**
 * Destroys the in-lodge load state; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFELoadStateInLodge::~cFELoadStateInLodge()
{
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadStateInLodge_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_117loadinlodge[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);

/**
 * Creates the in-lodge loading screen ("117loadinlodge") and plays its first frame.
 */
void cFELoadStateInLodge::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_117loadinlodge), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadStateInLodge_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the in-lodge loading state's onWidgetCreate has an empty body.
 */
void cFELoadStateInLodge::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadStateInLodge_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_pct[];
extern char str_pct_3dpct_pct[];
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" int sprintf2(char* buf, const char* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, char* text);

/**
 * Shows the loading percentage on the in-lodge loading screen's "%" text widget.
 *
 * Same as cFELoadHintState_onGainTransition(): the float at cAppMan_TheAppMan + 0x38 printed as "%3d%%".
 *
 * @return always 0
 */
bool cFELoadStateInLodge::onGainTransition(int)
{
    char buf[200];
    void* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_pct));
    if (obj != 0) {
        sprintf2(buf, str_pct_3dpct_pct, (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        cUIText_setUnicodeString(obj, buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cGameModeMan_cmpScores);
#ifdef SKIP_ASM
extern unsigned int cGameModeMan_uiFinalScores[];

/**
 * Compares two rider indices by their scores in cGameModeMan_uiFinalScores, higher score first (qsort comparator).
 *
 * cGameModeMan_sortScores() passes it to qsort() to sort cGameModeMan_iCharRank. The scores are compared unsigned.
 *
 * @param firstRider  the first rider index
 * @param secondRider  the second rider index
 * @return -1 when @p firstRider's score is higher, 1 when it is lower, 0 when equal
 */
extern "C" int cGameModeMan_cmpScores(int* firstRider, int* secondRider)
{
    unsigned int va = cGameModeMan_uiFinalScores[*firstRider];
    unsigned int vb = cGameModeMan_uiFinalScores[*secondRider];
    if (vb < va) {
        return -1;
    }
    return va != vb;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cGameModeMan_cmpTimes);
#ifdef SKIP_ASM
extern unsigned int cGameModeMan_uiFinalScores[];

/**
 * Compares two rider indices by their values in cGameModeMan_uiFinalScores, lower value first (qsort comparator).
 *
 * cGameModeMan_sortTimes() passes it to qsort() to sort cGameModeMan_iCharRank. The values are compared unsigned.
 *
 * @param firstRider  the first rider index
 * @param secondRider  the second rider index
 * @return -1 when @p firstRider's value is lower, 1 when it is higher, 0 when equal
 */
extern "C" int cGameModeMan_cmpTimes(int* firstRider, int* secondRider)
{
    unsigned int va = cGameModeMan_uiFinalScores[*firstRider];
    unsigned int vb = cGameModeMan_uiFinalScores[*secondRider];
    if (va < vb) {
        return -1;
    }
    return va != vb;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cGameModeMan_cmpRanks);
#ifdef SKIP_ASM
extern int cGameModeMan_iCharRank[];

/**
 * Compares two rider indices by their entries in cGameModeMan_iCharRank (qsort comparator), giving each rider's position in the
 * sorted order.
 *
 * cGameModeMan_sortScores() and cGameModeMan_sortTimes() use it to sort cGameModeMan_iRanking after cGameModeMan_iCharRank holds the ranked
 * riders. It never returns 0, which is harmless here because the entries of cGameModeMan_iCharRank are distinct.
 *
 * @param firstRider  the first rider index
 * @param secondRider  the second rider index
 * @return 1 when @p firstRider's entry is greater, otherwise -1
 */
extern "C" int cGameModeMan_cmpRanks(int* firstRider, int* secondRider)
{
    int va = cGameModeMan_iCharRank[*firstRider];
    int vb = cGameModeMan_iCharRank[*secondRider];
    if (vb < va) {
        return 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cStreamPause__cStreamPause);
#ifdef SKIP_ASM
void operator_delete(int* ptr);
extern void* cStreamPause_vtbl[];

/**
 * Destroys a stream-pause object of the base class: stores the base vtable cStreamPause_vtbl back and frees the object
 * when bit 0 of @p flags is set. Retail's out-of-line copy of the inline ~cStreamPause (main/streampause.h; slot 1 of
 * cStreamPause_vtbl, whose slots 2 and 3 are __pure_virtual); ~cGenericStreamPause compiles to the same code.
 *
 * @param flags  g++ destructor flags (bit 0: free with operator_delete)
 */
extern "C" void cStreamPause__cStreamPause(cStreamPause* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cStreamPause, self) = cStreamPause_vtbl;
#else
    self->cStreamPause::~cStreamPause();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

extern "C" void* cUIState__cUIState(void* self) __asm__("_$_8cUIState");

//100%
INCLUDE_ASM("fe/festateloadhint", cUIStateDisplayModePopup__cUIStateDisplayModePopup__FPv);
#ifdef SKIP_ASM
/**
 * Destroys the display-mode popup state (vtable cUIStateDisplayModePopup_vtbl) by running the cUIState destructor cUIState__cUIState().
 *
 * The g++ delete flags pass through untouched in the second argument register.
 *
 * @return cUIState__cUIState()'s return value
 */
#if RETAIL_VTABLES
void* cUIStateDisplayModePopup__cUIStateDisplayModePopup(void* self)
{
    return cUIState__cUIState(self);
}
#else
/**
 * Destroys the display-mode popup: nothing to free of its own, then the cUIState part.
 */
cUIStateDisplayModePopup::~cUIStateDisplayModePopup()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cUIStateDisplayModePopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
struct cUIText;
void cUIText_setAsciiString(cUIText* text, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern char str_supopup[];
extern char str_Title_b[];
extern char str_yes_c[];
extern char str_no_c[];
extern char str_The_display_mode_has_been_switched_to_Pr[];
extern char str_The_display_mode_has_been_set_to_interla[];
extern char str_kT_CMNContinue_c[];

/**
 * Creates the display-mode popup's "supopup" screen and fills in its message and buttons (onCreateScreen slot of
 * cUIStateDisplayModePopup_vtbl).
 *
 * Adds the screen through the engine (cUIEngine_addScreenByHashName()), stores it in mpScreen (+0x40) and plays frame
 * 0. The "Title" text gets "The display mode has been switched to Pr..." when the flag at +0x48 is 0, or "The display
 * mode has been set to interla..." otherwise; "yes" gets the localised "kT_CMNContinue"; "no" is hidden (setVisible,
 * slot 9, with 0) and made static (setStatic, slot 8, with 1). Starts the 300-frame countdown at +0x4C. The state is
 * pushed by cFEStateProgressive_onWidgetEvent() after the progressive-scan choice.
 */
void cUIStateDisplayModePopup::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_supopup), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Title_b));
    if (text != 0) {
        if (mInterlaced == 0)
            cUIText_setAsciiString(text, str_The_display_mode_has_been_switched_to_Pr);
        else
            cUIText_setAsciiString(text, str_The_display_mode_has_been_set_to_interla);
    }
    cUIText* text2 = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_yes_c));
    if (text2 != 0) {
        cUIText_setUnicodeStringByID(text2, GetHashValue32(str_kT_CMNContinue_c));
    }
    cUIThing* noButton = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_no_c));
    if (((char*)noButton) != 0) {
        noButton->setVisible(0);
        noButton->setStatic(1);
    }
    mConfirmTimer = 300;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cUIStateDisplayModePopup_onUpdate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
struct cUIText;
void cUIText_setAsciiString(cUIText* text, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");
extern char str_Title_b[];
extern char str_yes_c[];
extern char str_no_c[];
extern char str_The_display_mode_has_been_switched_to_Pr[];
extern char str_The_display_mode_has_been_set_to_interla[];
extern char str_kT_CMNContinue_c[];

/**
 * Counts down the display-mode popup's confirm timer and, when it runs out unanswered, switches back to interlaced
 * output (onUpdate slot of cUIStateDisplayModePopup_vtbl).
 *
 * When the counter at +0x4C reaches 0 while the flag at +0x48 is 0 (the "switched to progressive" message), sets the
 * flag to 1, rewrites "Title", "yes" and "no" as cUIStateDisplayModePopup_onCreateScreen() does (so the text now says the mode was set to
 * interlaced) and calls cGraphicsMan_TheGraphicsMan's SetDTV (slot 8) with 0. Always ends with cUIState_onUpdate().
 */
void cUIStateDisplayModePopup::onUpdate()
{
    if (mConfirmTimer != 0) {
        if (--mConfirmTimer == 0) {
            if (mInterlaced == 0) {
                mInterlaced = 1;
                cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Title_b));
                if (text != 0) {
                    if (mInterlaced == 0)
                        cUIText_setAsciiString(text, str_The_display_mode_has_been_switched_to_Pr);
                    else
                        cUIText_setAsciiString(text, str_The_display_mode_has_been_set_to_interla);
                }
                cUIText* text2 = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_yes_c));
                if (text2 != 0) {
                    cUIText_setUnicodeStringByID(text2, GetHashValue32(str_kT_CMNContinue_c));
                }
                cUIThing* noButton = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_no_c));
                if (((char*)noButton) != 0) {
                    noButton->setVisible(0);
                    noButton->setStatic(1);
                }
                cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
                ps2GraphicsMan->SetDTV(0);
            }
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cUIStateDisplayModePopup_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateMemCard_cFEStateMemCard1(void* self, void* engine);
extern "C" void cUIStateStack_push(void* list, void* item);
extern char str_yes_c[];
extern char str_cFEStateMemCard[];

/**
 * Handles a button press on the display-mode popup: "yes" (accept, kONNEXT) pushes a new memory-card load state.
 *
 * The state is a 584-byte "cFEStateMemCard" built by cFEStateMemCard_cFEStateMemCard1() on this state's engine and pushed on its state
 * stack (mpEngine +0x18). Other buttons and events do nothing. onWidgetEvent slot of cUIStateDisplayModePopup_vtbl.
 *
 * @param item  the widget (ignored when 0); its hash name is at +0x38
 * @param msg  the widget event
 */
#if RETAIL_VTABLES
extern "C" void cUIStateDisplayModePopup_onWidgetEvent(cUIState* self, void* item, int msg)
{
    if (item != 0) {
        if (msg == cUIState::kONNEXT) {
            int hash = *(int*)((char*)item + 0x38);
            if (hash == GetHashValue32(str_yes_c)) {
                void* state = cFEStateMemCard_cFEStateMemCard1(cMemMan_alloc(584, str_cFEStateMemCard, 0, 0), self->mpEngine);
                cUIStateStack_push((char*)self->mpEngine + 0x18, state);
            }
        }
    }
}
#else
/**
 * Handles a button press on the display-mode popup: "yes" (kONNEXT) pushes a new memory-card state on this state's
 * engine. Other buttons and events do nothing.
 *
 * @param pWidget  the button (ignored when null)
 * @param Event  the widget event
 */
void cUIStateDisplayModePopup::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget != 0 && Event == kONNEXT && pWidget->mHashName == GetHashValue32(str_yes_c)) {
        cUIStateStack_push(&mpEngine->mStateStack, new (str_cFEStateMemCard, 0, 0) cFEStateMemCard(mpEngine));
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cUIStateDisplayModePopup_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers 257 to menu event kONNEXT and 0 to everything else (onWidgetMenu slot of cUIStateDisplayModePopup_vtbl).
 *
 * @param pMenu  the menu (unused)
 * @param Event  the menu event
 * @param index  the menu item (unused)
 * @return 257 (0x101) for kONNEXT, else 0
 */
int cUIStateDisplayModePopup::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cGameLoadState_widgetCreateMultiP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* memset(void* dst, int c, int n);
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);
extern "C" int cBENewRaceInterface_getLocationName1(void* iface);
extern char str_pct_s_pct_S_b[];
extern char str_Location_Text[];
extern char str_kT_Peak1name_b[];
extern char str_kT_Peak2name_b[];
extern char str_kT_Peak3name_c[];
extern char str_Title_Multi_Race[];
extern char str_Title_Multi_SS[];
extern char str_Title_Multi_BA[];
extern char str_Title_Multi_SP[];
extern char str_Title_Multi_BC[];

struct sVEntry_246278 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

static inline unsigned short* Loc_246278(char* key)
{
#if RETAIL_VTABLES
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_246278* vt = (sVEntry_246278*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(key));
#else
    return SSXApp->FELocale->getStringByHash(GetHashValue32(key));
#endif /* RETAIL_VTABLES */
}

static inline void Fmt_246278(char* buf, char* fmt, char* key, void* iface)
{
    unsigned short* str = Loc_246278(key);
    sprintf2(buf, fmt, str, cBENewRaceInterface_getLocationName1(iface));
}

static inline bool IsId_246278(cUIThing* pWidget, char* key)
{
    int id = pWidget->mHashName;
    return id == GetHashValue32(key);
}

/**
 * Fills in one widget of the online load screen as it is created: the location text or the game-mode title.
 *
 * cGameLoadState_onWidgetCreate() calls it when the game path (cBENewRaceInterface_newRace.cGamePath) is
 * kGAMEPATH_MULTIPLAYER (online). "Location Text" gets "%s-%S" of the localised peak name
 * ("kT_Peak1name".."kT_Peak3name" by cBENewRaceInterface_getLocationPeak1(), the location's peak) and the location name
 * (cBENewRaceInterface_getLocationName1()). Otherwise the title widget matching the game mode (newRace.cGameMode) is
 * shown (setVisible, slot 9, with 1): "Title_Multi_Race" for modes 0 and 4, "_SS" 1, "_BA" 2, "_SP" 3, "_BC" 5 and 6.
 *
 * @param pWidget  the widget being created
 */
void cGameLoadState::widgetCreateMultiP(cUIThing* pWidget)
{
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
    if (IsId_246278(pWidget, str_Location_Text)) {
        char buf[200];
        memset(buf, 0, 200);
        char* fmt = str_pct_s_pct_S_b;
        switch (cBENewRaceInterface_getLocationPeak1(iface)) {
        case kPEAK_1:
            Fmt_246278(buf, fmt, str_kT_Peak1name_b, iface);
            break;
        case kPEAK_2:
            Fmt_246278(buf, fmt, str_kT_Peak2name_b, iface);
            break;
        case kPEAK_3:
            Fmt_246278(buf, fmt, str_kT_Peak3name_c, iface);
            break;
        }
        cUIText_setUnicodeString(pWidget, buf);
        return;
    }
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
        if (IsId_246278(pWidget, str_Title_Multi_Race)) pWidget->setVisible(1);
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (IsId_246278(pWidget, str_Title_Multi_SS)) pWidget->setVisible(1);
        break;
    case kGAMEMODE_BIGAIR:
        if (IsId_246278(pWidget, str_Title_Multi_BA)) pWidget->setVisible(1);
        break;
    case kGAMEMODE_HALFPIPE:
        if (IsId_246278(pWidget, str_Title_Multi_SP)) pWidget->setVisible(1);
        break;
    case kGAMEMODE_FREERIDE:
        if (IsId_246278(pWidget, str_Title_Multi_Race)) pWidget->setVisible(1);
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (IsId_246278(pWidget, str_Title_Multi_BC)) pWidget->setVisible(1);
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (IsId_246278(pWidget, str_Title_Multi_BC)) pWidget->setVisible(1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cGameLoadState_widgetCreateQP);
#ifdef SKIP_ASM
extern "C" int cBENewRaceInterface_getLocationID(void* iface);
extern "C" int cBENewRaceInterface_getLocationDifficulty(void* iface, int idx);
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int a1);
extern "C" const char* cBECharacterInterface_getShortName(void* iface, int a1);
extern "C" int cBEStatInterface_getStatLevel(void* iface, int id);
extern "C" void* strcpy1(void* dst, void* src);
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);
extern char str_Location[];
extern char str_Title_Quick_Race[];
extern char str_Title_Quick_SS[];
extern char str_Title_Quick_BA[];
extern char str_Title_Quick_SP[];
extern char str_Title_Quick_BC[];
extern char str_et_race[];
extern char str_et_SS[];
extern char str_et_BA[];
extern char str_et_SP[];
extern char str_et_TChal[];
extern char str_et_PChal[];
extern char str_ec_beg[];
extern char str_ec_inter[];
extern char str_ec_expert[];
extern char str_vert_drop_percent[];
extern char str_kT_OVRCMNNumberOfFeet[];
extern char str_cou_leng_percent[];
extern char str_rider_name_c[];
extern char str_player_rank_num[];
extern char str_kT_OVRCMNLevelNum[];
extern char str_map_box[];

// 17 per-event values (two rodata tables copied to the stack)
struct sTable17_2464E8 {
    int v[17];
};
extern sTable17_2464E8 D_0047BAE0;
extern sTable17_2464E8 D_0047BB28;

// tBEBraggingRights (be/beintoption.h) with its flag word as bits, under their [O] names.
struct sOptTriple_2464E8 {
    unsigned int FastRecovery : 1;
    unsigned int Level1Character : 1;
    int StartingPoints;
    int HeadStartSecs;
};
extern sOptTriple_2464E8 cBERules_mRules[];

struct sVEnt_2464E8 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

static inline unsigned short* Loc_2464E8(char* key)
{
#if RETAIL_VTABLES
    cFELocale* o = SSXApp->FELocale;
    sVEnt_2464E8* vt = (sVEnt_2464E8*)VPTR_OF(cUILocaleInterface, o);
    return vt[4].fn(vthis(o, vt[4]), GetHashValue32(key));
#else
    return SSXApp->FELocale->getStringByHash(GetHashValue32(key));
#endif /* RETAIL_VTABLES */
}

static inline bool IsId_2464E8(cUIThing* pWidget, char* key)
{
    int id = pWidget->mHashName;
    return id == GetHashValue32(key);
}

static inline void Fmt_2464E8(char* buf, char* fmt, char* key, void* iface)
{
    unsigned short* str = Loc_2464E8(key);
    sprintf2(buf, fmt, str, cBENewRaceInterface_getLocationName1(iface));
}

/**
 * Fills in one widget of the offline load screen as it is created: location, titles, course stats, rider name and
 * level, and the map image.
 *
 * cGameLoadState_onWidgetCreate() calls it when the game path (newRace.cGamePath) is not kGAMEPATH_MULTIPLAYER.
 * "Location" gets the peak and location name as in cGameLoadState_widgetCreateMultiP(). The widgets matching the game
 * mode (cBENewRaceInterface_newRace.cGameMode) are shown (setVisible, slot 9, with 1): "Title_Quick_Race/SS/BA/SP/BC"
 * (modes 0/4, 1, 2, 3, 5/6) and "et_race/SS/BA/SP/TChal/PChal" (modes 0, 1, 2, 3, 5, 6), and "ec_beg/inter/expert" by
 * the location's cBENewRaceInterface_getLocationDifficulty() value (0-2). "vert_drop_percent" and "cou_leng_percent"
 * get "kT_OVRCMNNumberOfFeet" with the location's entry in the 17-entry tables D_0047BB28 and D_0047BAE0. "rider_name"
 * gets the first human rider's short name (cBECharacterInterface_getShortName()), "player_rank_num" gets
 * "kT_OVRCMNLevelNum" with the rider's level (cBEStatInterface_getStatLevel(), or 1 when bit 1 of the rule record
 * cBERules_mRules[rider] is set), and "map box" takes the portrait texture (mTextureID, clearing mpTextureElem) that
 * cFELoadScreen_loadTexture() loaded into the load screen at +0x48 (its +0x10), when there is one.
 *
 * @param pWidget  the widget being created
 */
void cGameLoadState::widgetCreateQP(cUIThing* pWidget)
{
    sTable17_2464E8 tA = D_0047BAE0;
    sTable17_2464E8 tB = D_0047BB28;
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
    char buf[200];
    unsigned short fmtA[100];
    unsigned short fmtB[100];
    if (IsId_2464E8(pWidget, str_Location)) {
        memset(buf, 0, 200);
        char* fmt = str_pct_s_pct_S_b;
        switch (cBENewRaceInterface_getLocationPeak1(iface)) {
        case kPEAK_1:
            Fmt_2464E8(buf, fmt, str_kT_Peak1name_b, iface);
            break;
        case kPEAK_2:
            Fmt_2464E8(buf, fmt, str_kT_Peak2name_b, iface);
            break;
        case kPEAK_3:
            Fmt_2464E8(buf, fmt, str_kT_Peak3name_c, iface);
            break;
        }
        cUIText_setUnicodeString(pWidget, buf);
        return;
    }
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
        if (IsId_2464E8(pWidget, str_Title_Quick_Race)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (IsId_2464E8(pWidget, str_Title_Quick_SS)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_BIGAIR:
        if (IsId_2464E8(pWidget, str_Title_Quick_BA)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_HALFPIPE:
        if (IsId_2464E8(pWidget, str_Title_Quick_SP)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_FREERIDE:
        if (IsId_2464E8(pWidget, str_Title_Quick_Race)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (IsId_2464E8(pWidget, str_Title_Quick_BC)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (IsId_2464E8(pWidget, str_Title_Quick_BC)) { pWidget->setVisible(1); return; }
        break;
    }
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
        if (IsId_2464E8(pWidget, str_et_race)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (IsId_2464E8(pWidget, str_et_SS)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_BIGAIR:
        if (IsId_2464E8(pWidget, str_et_BA)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_HALFPIPE:
        if (IsId_2464E8(pWidget, str_et_SP)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (IsId_2464E8(pWidget, str_et_TChal)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (IsId_2464E8(pWidget, str_et_PChal)) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_NUM:
        break;
    }
    switch (cBENewRaceInterface_getLocationDifficulty(iface, cBENewRaceInterface_getLocationID(iface))) {
    case 0:
        if (IsId_2464E8(pWidget, str_ec_beg)) { pWidget->setVisible(1); return; }
        break;
    case 1:
        if (IsId_2464E8(pWidget, str_ec_inter)) { pWidget->setVisible(1); return; }
        break;
    case 2:
        if (IsId_2464E8(pWidget, str_ec_expert)) { pWidget->setVisible(1); return; }
        break;
    }
    if (IsId_2464E8(pWidget, str_vert_drop_percent)) {
        strcpy1(fmtA, Loc_2464E8(str_kT_OVRCMNNumberOfFeet));
        sprintf1((unsigned short*)buf, fmtA, tB.v[cBENewRaceInterface_getLocationID(iface)]);
        cUIText_setUnicodeString(pWidget, buf);
    } else if (IsId_2464E8(pWidget, str_cou_leng_percent)) {
        strcpy1(fmtB, Loc_2464E8(str_kT_OVRCMNNumberOfFeet));
        sprintf1((unsigned short*)buf, fmtB, tA.v[cBENewRaceInterface_getLocationID(iface)]);
        cUIText_setUnicodeString(pWidget, buf);
    } else if (IsId_2464E8(pWidget, str_rider_name_c)) {
        void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
        void* iface2 = cBE_getInterface_Fv(cBE_getBE(), 2);
        cUIText_setAsciiString((cUIText*)pWidget,
            cBECharacterInterface_getShortName(iface2, cBENewPlayerInterface_getHumanRider(iface1, 0)));
    } else if (IsId_2464E8(pWidget, str_player_rank_num)) {
        void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
        void* iface3 = cBE_getInterface_Fv(cBE_getBE(), 3);
        strcpy1(fmtA, Loc_2464E8(str_kT_OVRCMNLevelNum));
        int v = cBEStatInterface_getStatLevel(iface3, cBENewPlayerInterface_getHumanRider(iface1, 0));
        int idx = cBENewPlayerInterface_getHumanRider(iface1, 0);
        sprintf1((unsigned short*)buf, fmtA, cBERules_mRules[idx].Level1Character ? 1 : v);
        cUIText_setUnicodeString(pWidget, buf);
    } else if (IsId_2464E8(pWidget, str_map_box)) {
        cGameLoadScreen* loadScreen = mpParentModule;
        if (((char*)loadScreen) != 0) {
            int v = loadScreen->mTexID[0];
            if (v != 0) {
                cUIIcon* mapBox = (cUIIcon*)pWidget;
                mapBox->mTextureID = v;
                mapBox->mpTextureElem = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cGameLoadState_showPlayerStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry_6CF8<void> is a raw slot). Virtual calls in this unit go through these by hand.
template <class F> struct sVEntry_6CF8 {
    short delta;
    short index;
    F* fn;
};

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);

extern "C" int sprintf(char* buf, const char* fmt, ...);

extern "C" void cUIText_setUnicodeString(void* obj, char* text);

extern "C" void* cBE_getBE();

// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");


void cUIText_setAsciiString(cUIText* text, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");


extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int a1);

extern "C" int cBEStatInterface_getStatLevel(void* iface, int id);

extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);

extern sOptTriple_2464E8 cBERules_mRules[];

extern "C" signed char cBEStatInterface_getSpeed(void* self, int rider);
extern "C" signed char cBEStatInterface_getAccel(void* self, int rider);
extern "C" signed char cBEStatInterface_getTrick(void* self, int rider);
extern "C" signed char cBEStatInterface_getEdging(void* self, int rider);
extern "C" signed char cBEStatInterface_getSpin(void* self, int rider);
extern "C" signed char cBEStatInterface_getToughness(void* self, int rider);
extern "C" signed char cBEStatInterface_getStability(void* self, int rider);
extern "C" void cUIProgress_setValue(void* self, int pos);
extern char str_100[];
extern char str_0_d[];
extern char str_00pb[];
extern char str_pct_d_g_6CF8[] __asm__("str_pct_d_g");
extern char str_ranking00[];
extern char str_ranking01[];
extern char str_kT_CMNLvNum[];
// The network game state (dirtysock/tagsunk sNetState); the unit declares cBENetworkInterface_networkOpt as int[]
// below.
struct sNetState_6CF8 {
    int active;                     // 0x000
    int f4;                         // 0x004
    char pad_0x008[0x4A8 - 0x8];
    unsigned char stats[7];         // 0x4A8 (cBENetworkInterface_networkOpt.oppCharacterAttributes)
};
// Inline copy of the BE stat-block getter (cBENetworkInterface_getOpponentAttributes).
static inline unsigned char* GetStats_6CF8() { return cBENetworkInterface_networkOpt.oppCharacterAttributes; }
// PORT: the widget name templates are splat-named literals; copied from the symbols as char-array structs.
struct sName4_6CF8 { char c[4]; };
struct sName2_6CF8 { char c[2]; };
struct sName5_6CF8 { char c[5]; };

/**
 * Shows one player's level and seven attribute bars on the online load screen.
 *
 * Does nothing unless the game path (newRace.cGamePath) is kGAMEPATH_MULTIPLAYER (online). The level is
 * cBEStatInterface_getStatLevel() for the player's human rider (1 when bit 1 of the rule record cBERules_mRules[rider]
 * is set) and the stats are the rider's seven attributes (cBEStatInterface_getAccel, cBEStatInterface_getEdging,
 * cBEStatInterface_getSpeed, cBEStatInterface_getSpin, cBEStatInterface_getStability, cBEStatInterface_getToughness,
 * cBEStatInterface_getTrick). With a comm system (cCommSystem_mCommSystem) and either player 1 or a ranked game
 * (cBENetworkInterface_networkOpt.bIsRankedGame): a ranked game shows level 8 and all stats 40, the rule bit shows all
 * stats 5, otherwise the level is the sum of oppCharacterAttributes / 35 and the stats come from the BE stat block
 * cBENetworkInterface_networkOpt.oppCharacterAttributes. Writes the level ("%d") into "ranking00" or "ranking01"; for
 * each stat i shows label "<player+1>0<i>" (setVisible 1, text "kT_CMNLvNum" with stat / 5) and sets bar
 * "<player><i>pb" to range 55 (+0x80) and value stat (cUIProgress_setValue()). The picture widget "<player>" takes this
 * player's portrait texture (+0x10 or +0x14 of the load screen at +0x48, loaded by cFELoadScreen_loadTexture()).
 * cGameLoadState_onCreateScreen() and cGameLoadState_onGainTransition() call it for players 0 and 1.
 *
 * @param player  the player slot (0 or 1)
 */
void cGameLoadState::showPlayerStats(char player)
{
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        sName4_6CF8 statName = *(sName4_6CF8*)str_100;
        sName2_6CF8 picName = *(sName2_6CF8*)str_0_d;
        sName5_6CF8 barName = *(sName5_6CF8*)str_00pb;
        int stats[12];                  // 7 used; the frame has room for 12 (buf sits at sp+0x60)
        char buf[0x20];
        unsigned short text[100];
        picName.c[0] = player + '0';
        statName.c[0] = player + '1';
        void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
        int idx = cBENewPlayerInterface_getHumanRider(iface1, player != 0);
        void* iface3 = cBE_getInterface_Fv(cBE_getBE(), 3);
        int rank = cBEStatInterface_getStatLevel(iface3, cBENewPlayerInterface_getHumanRider(iface1, player != 0));
        if (cBERules_mRules[cBENewPlayerInterface_getHumanRider(iface1, player != 0)].Level1Character) {
            rank = 1;
        }
        cBE_getInterface_Fv(SSXApp->BE, 7);
        if (cCommSystem_mCommSystem != 0 && (player == 1 || cBENetworkInterface_networkOpt.bIsRankedGame != 0)) {
            if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
                rank = 8;
                for (int i = 0; i < 7; i++) {
                    stats[i] = 40;
                }
            } else if (cBERules_mRules[idx].Level1Character) {
                for (int i = 0; i < 7; i++) {
                    stats[i] = 5;
                }
            } else {
                int sum = 0;
                for (int i = 0; i < 7; i++) {
                    sum += cBENetworkInterface_networkOpt.oppCharacterAttributes[i];
                }
                rank = sum / 35;
                unsigned char* statBlock = GetStats_6CF8();
                for (int i = 0; i < 7; i++) {
                    stats[i] = statBlock[i];
                }
            }
        } else {
            if (cBERules_mRules[idx].Level1Character) {
                for (int i = 0; i < 7; i++) {
                    stats[i] = 5;
                }
            } else {
                stats[0] = cBEStatInterface_getAccel(iface3, idx);
                stats[1] = cBEStatInterface_getEdging(iface3, idx);
                stats[2] = cBEStatInterface_getSpeed(iface3, idx);
                stats[3] = cBEStatInterface_getSpin(iface3, idx);
                stats[4] = cBEStatInterface_getStability(iface3, idx);
                stats[5] = cBEStatInterface_getToughness(iface3, idx);
                stats[6] = cBEStatInterface_getTrick(iface3, idx);
            }
        }
        // fmt stays in $18 across both GetHashValue32/getObjectByHashName calls: the target computes
        // the full address before the player test (a literal is rematerialised at the sprintf).
        char* fmt = str_pct_d_g_6CF8;
        void* obj;
        if (player == 0) {
            obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ranking00));
        } else {
            obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ranking01));
        }
        sprintf(buf, fmt, rank);
        if (obj != 0) {
            cUIText_setAsciiString((cUIText*)obj, buf);
        }
        for (int i = 0; i < 7; i++) {
            statName.c[2] = i + '0';
            cUIThing* label = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(statName.c));
            barName.c[0] = player + '0';
            barName.c[1] = i + '0';
            char* bar = (char*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(barName.c));
            if (label != 0 && bar != 0) {
                int statValue = stats[i];
                int level = statValue / 5;
#if RETAIL_VTABLES
                cFELocale* locale = SSXApp->FELocale;
                sVEntry_6CF8<void*(void*, int)>* vt = (sVEntry_6CF8<void*(void*, int)>*)VPTR_OF(cUILocaleInterface, locale);
                sprintf1(text, (unsigned short*)vt[4].fn(vthis(locale, vt[4]), GetHashValue32(str_kT_CMNLvNum)), level);
#else
                sprintf1(text, SSXApp->FELocale->getStringByHash(GetHashValue32(str_kT_CMNLvNum)), level);
#endif /* RETAIL_VTABLES */
                label->setVisible(1);
                cUIText_setUnicodeString(label, (char*)text);
                *(int*)(bar + 0x80) = 55;
                cUIProgress_setValue(bar, statValue);
            }
        }
        cUIIcon* pic = (cUIIcon*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(picName.c));
        cGameLoadScreen* loadScreen = mpParentModule;
        if (loadScreen != 0 && ((char*)pic) != 0) {
            int portraitTexture = loadScreen->mTexID[player];
            if (portraitTexture != 0) {
                pic->mTextureID = portraitTexture;
                pic->mpTextureElem = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadState_InitwidgetMultiP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Declarations shared by the functions of this unit.
struct cUIText;

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);

extern "C" int sprintf(char* buf, const char* fmt, ...);

extern "C" void cUIText_setUnicodeString(void* obj, char* text);

extern "C" void* cBE_getBE();

// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");

extern unsigned int cGameModeMan_uiFinalScores[];

void cUIText_setAsciiString(cUIText* text, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");


extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int a1);

extern "C" int cBEStatInterface_getStatLevel(void* iface, int id);

extern "C" void* strcpy1(void* dst, void* src);

extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);

extern char str_kT_OVRCMNLevelNum[];


// PORT: the widget name templates are splat-named literals; copied from the symbols as char-array structs.
struct sName19_72C0 { char c[19]; };
struct sName12_72C0 { char c[12]; };
struct sName10_72C0 { char c[10]; };
struct sName8_72C0 { char c[8]; };
struct sName7_72C0 { char c[7]; };
struct sName2_72C0 { char c[2]; };
extern char str_1_Player_rank_numb[];
extern char str_1_rank[];
extern char str_1_time[];
extern char str_1knockdowns[];
extern char str_1wipeouts[];
extern char str_1tricks[];
extern char str_1handplants[];
extern char str_1ubertricks[];
extern char str_1ubergrinds[];
extern char str_0_d[];
// PORT: the literal "%d" (strcpy of a constant expands to an aligned 3-byte copy).
extern char str_pct_d_g[] __attribute__((aligned(8)));
extern char str_Time[];
extern char str_Score[];
extern int cGameModeMan_iRanking[];
extern "C" void* cGameModeMan_getGM();
extern "C" char* cBEScoreInterface_getPlayerLastCompletedEventStats(void* iface, int a1);
extern "C" unsigned int fptoui(float f);
extern "C" char* formatMinutesSeconds(int v);
extern "C" char* strcpy(char* dst, const char* src);


// The player index is a char parameter (the caller in onCreateScreen declares it int); bound by asm label.

/**
 * Fills one player's column of the two-player loading screen with that rider's stats and picture.
 *
 * Widget names start with the side number ("1 rank", "2 time", ...). Fills rank number, level
 * (kT_OVRCMNLevelNum;
 * fixed at 8 in a ranked online game), time (kGAMEMODE_RACE and kGAMEMODE_TIMECHALLENGE) or score, knockdowns,
 * wipeouts, tricks, handplants, ubertricks and ubergrinds. In an online game the client swaps the player index, so each
 * side shows
 * the same rider on both machines.
 *
 * @param player  screen side, 0 or 1 (On Tour iHuman)
 */
void cFELoadState::InitwidgetMultiP(char player)
{
    sName19_72C0 rankNumName = *(sName19_72C0*)str_1_Player_rank_numb;
    sName7_72C0 rankName = *(sName7_72C0*)str_1_rank;
    sName7_72C0 timeName = *(sName7_72C0*)str_1_time;
    sName12_72C0 knockdownsName = *(sName12_72C0*)str_1knockdowns;
    sName10_72C0 wipeoutsName = *(sName10_72C0*)str_1wipeouts;
    sName8_72C0 tricksName = *(sName8_72C0*)str_1tricks;
    sName12_72C0 handplantsName = *(sName12_72C0*)str_1handplants;
    sName12_72C0 ubertricksName = *(sName12_72C0*)str_1ubertricks;
    sName12_72C0 ubergrindsName = *(sName12_72C0*)str_1ubergrinds;
    char buf[0x20];
    char fmt[0x20];
    char side = player;
    cBE_getInterface_Fv(SSXApp->BE, 7);
    if (cBENetworkInterface_networkOpt.bIsHost == 0 && cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        player = !player;
    }
    if (side == 1) {
        rankNumName.c[0] = '2';
        rankName.c[0] = '2';
        timeName.c[0] = '2';
        knockdownsName.c[0] = '2';
        wipeoutsName.c[0] = '2';
        tricksName.c[0] = '2';
        handplantsName.c[0] = '2';
        ubertricksName.c[0] = '2';
        ubergrindsName.c[0] = '2';
    }
    void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    void* iface3 = cBE_getInterface_Fv(cBE_getBE(), 3);
    cGameModeMan_getGM();
    void* iface8 = cBE_getInterface_Fv(cBE_getBE(), 8);
    tRiderStats* st = (tRiderStats*)cBEScoreInterface_getPlayerLastCompletedEventStats(iface8, cBENewPlayerInterface_getHumanRider(iface1, player != 0));
    void* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(rankNumName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, cGameModeMan_iRanking[player] + 1);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(rankName.c));
    if (obj != 0) {
        cBE_getInterface_Fv(SSXApp->BE, 7);
        int rank;
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
            rank = 8;
        } else {
            rank = cBEStatInterface_getStatLevel(iface3, cBENewPlayerInterface_getHumanRider(iface1, player != 0));
        }
        unsigned short fmtw[50];
        unsigned short text[100];
#if RETAIL_VTABLES
        cFELocale* o = SSXApp->FELocale;
        sVEntry<void*(void*, int)>* vt = (sVEntry<void*(void*, int)>*)VPTR_OF(cUILocaleInterface, o);
        strcpy1(fmtw, vt[4].fn(vthis(o, vt[4]), GetHashValue32(str_kT_OVRCMNLevelNum)));
#else
        strcpy1(fmtw, SSXApp->FELocale->getStringByHash(GetHashValue32(str_kT_OVRCMNLevelNum)));
#endif /* RETAIL_VTABLES */
        sprintf1(text, fmtw, rank);
        cUIText_setUnicodeString(obj, (char*)text);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(timeName.c));
    if (obj != 0) {
        if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE) {
            int i = cBENewPlayerInterface_getHumanRider(iface1, player != 0);
            unsigned int seconds = fptoui((float)cGameModeMan_uiFinalScores[i] * (1.0f / 60.0f));
            cUIThing* o = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Time));
            if (o != 0) {
                o->setVisible(1);
            }
            strcpy(buf, formatMinutesSeconds(seconds));
        } else {
            int i = cBENewPlayerInterface_getHumanRider(iface1, player != 0);
            unsigned int score = cGameModeMan_uiFinalScores[i];
            cUIThing* o = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Score));
            if (o != 0) {
                o->setVisible(1);
            }
            sprintf(buf, str_pct_d_g, score);
        }
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(knockdownsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumFrags);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(wipeoutsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumWipeouts);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(tricksName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumTricksLanded);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(handplantsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumHandplants);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(ubertricksName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumUberTricks);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(ubergrindsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumUberGrindTricks);
        cUIText_setAsciiString((cUIText*)obj, buf);
    }
    sName2_72C0 picName = *(sName2_72C0*)str_0_d;
    picName.c[0] = side + '0';
    cUIIcon* pic = (cUIIcon*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(picName.c));
    cFELoadScreen* loadInfo = mpParentModule;
    if (loadInfo != 0 && ((char*)pic) != 0) {
        int textureId = loadInfo->mTexID[player];
        if (textureId != 0) {
            pic->mTextureID = textureId;
            pic->mpTextureElem = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadhint", cFELoadState_widgetCreateQP);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
struct cUIText;
void cUIText_setAsciiString(cUIText* text, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, int a1);
extern "C" char* cBEScoreInterface_getPlayerLastCompletedEventStats(void* iface, int a1);
extern "C" const char* cBECharacterInterface_getShortName(void* iface, int a1);
extern "C" int cBEStatInterface_getStatLevel(void* iface, int id);
extern "C" void strcpy3(void* dst, const char* s);
extern "C" void* strcpy1(void* dst, void* src);
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);
extern "C" void cUIText_setUnicodeString(void* obj, char* text);
extern "C" double fptodp(float f);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_pct_d_g[];
extern char str_kT_OVRCMNLevelNum[];
extern char str_results_rider[];
extern char str_results_ranking[];
extern char str_results_knockdown[];
extern char str_results_wipeouts[];
extern char str_results_ubertricks[];
extern char str_results_ubergrinds[];
extern char str_results_handplants[];
extern char str_results_grabtime[];
extern char str_results_best_combo[];
// PORT: the literal "%02.0f:%02.0f" (strcpy of a constant expands to an aligned 14-byte copy);
// splat names it, so copy from the symbol with the literal's length and rodata alignment.
extern char str_pct_02_0f_pct_02_0f_d[] __attribute__((aligned(8)));

static inline int wHash_7AB0(char* w) { return *(int*)(w + 0x38); }

struct sVEnt_7AB0 { short delta; short index; void* (*fn)(void*, int); };

/**
 * Fills one widget of the single-player loading screen with the human rider's stats, chosen by widget name.
 *
 * Handles results_rider (short name), results_ranking (level, kT_OVRCMNLevelNum), results_knockdown,
 * results_wipeouts, results_ubertricks, results_ubergrinds, results_handplants, results_grabtime (mm:ss) and
 * results_best combo; other widgets are left alone.
 *
 * @param widget  the widget being created (On Tour cUIThing* pWidget)
 */
void cFELoadState::widgetCreateQP(cUIThing* widget)
{
    void* iface1 = cBE_getInterface_Fv(cBE_getBE(), 1);
    void* iface2 = cBE_getInterface_Fv(cBE_getBE(), 2);
    void* iface3 = cBE_getInterface_Fv(cBE_getBE(), 3);
    void* iface8 = cBE_getInterface_Fv(cBE_getBE(), 8);
    tRiderStats* st = (tRiderStats*)cBEScoreInterface_getPlayerLastCompletedEventStats(iface8, cBENewPlayerInterface_getHumanRider(iface1, 0));
    unsigned short text[0x18];
    unsigned short fmtw[0x20];
    if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_rider)) {
        strcpy3(text, cBECharacterInterface_getShortName(iface2, cBENewPlayerInterface_getHumanRider(iface1, 0)));
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_ranking)) {
#if RETAIL_VTABLES
        cFELocale* locale = SSXApp->FELocale;
        sVEnt_7AB0* vt = (sVEnt_7AB0*)VPTR_OF(cUILocaleInterface, locale);
        strcpy1(fmtw, vt[4].fn(vthis(locale, vt[4]), GetHashValue32(str_kT_OVRCMNLevelNum)));
#else
        strcpy1(fmtw, SSXApp->FELocale->getStringByHash(GetHashValue32(str_kT_OVRCMNLevelNum)));
#endif /* RETAIL_VTABLES */
        sprintf1(text, fmtw, cBEStatInterface_getStatLevel(iface3, cBENewPlayerInterface_getHumanRider(iface1, 0)));
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_knockdown)) {
        strcpy3(fmtw, str_pct_d_g);
        sprintf1(text, fmtw, st->NumFrags);
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_wipeouts)) {
        strcpy3(fmtw, str_pct_d_g);
        sprintf1(text, fmtw, st->NumWipeouts);
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_ubertricks)) {
        strcpy3(fmtw, str_pct_d_g);
        sprintf1(text, fmtw, st->NumUberTricks);
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_ubergrinds)) {
        strcpy3(fmtw, str_pct_d_g);
        sprintf1(text, fmtw, st->NumUberGrindTricks);
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_handplants)) {
        strcpy3(fmtw, str_pct_d_g);
        sprintf1(text, fmtw, st->NumHandplants);
        cUIText_setUnicodeString(widget, (char*)text);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_grabtime)) {
        int totalSeconds = (int)st->GrabTime;
        int min = totalSeconds / 60;
        int sec = totalSeconds % 60;
        char fmt[0x20];
        char buf[0x20];
        __builtin_memcpy(fmt, str_pct_02_0f_pct_02_0f_d, sizeof("%02.0f:%02.0f"));
        sprintf(buf, fmt, fptodp((float)min), fptodp((float)sec));
        cUIText_setAsciiString((cUIText*)widget, buf);
    } else if (wHash_7AB0(((char*)widget)) == GetHashValue32(str_results_best_combo)) {
        strcpy3(fmtw, str_pct_d_g);
        sprintf1(text, fmtw, st->LongestCombo);
        cUIText_setUnicodeString(widget, (char*)text);
    }
}
#endif

extern "C" void* func_00242EB8(int, int);

//100%
INCLUDE_ASM("fe/festateloadhint", func_00247E20__FPv);
#ifdef SKIP_ASM
/**
 * Runs a static-constructor pass: calls func_00242EB8(1, 0xFFFF), the static initialiser of the SSXApp globals.
 *
 * It is entry +0x2C of the global constructor table __CTOR_LIST__; func_00247E40 is its destructor twin. The declared
 * parameter is not used.
 *
 * @return func_00242EB8()'s result
 */
void* func_00247E20(void* self)
{
    return func_00242EB8(1, 0xffff);
}
#endif

extern "C" void* func_00242EB8(int, int);

//100%
INCLUDE_ASM("fe/festateloadhint", func_00247E40__FPv);
#ifdef SKIP_ASM
/**
 * Runs a static-destructor pass: calls func_00242EB8(0, 0xFFFF), destroying what func_00247E20 constructed.
 *
 * It is entry +0x10 of the global destructor table D_0043CEE4. The declared parameter is not used.
 *
 * @return func_00242EB8()'s result
 */
void* func_00247E40(void* self)
{
    return func_00242EB8(0, 0xffff);
}
#endif

