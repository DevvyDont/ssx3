#include "common.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "ui/uimenu.h"
#include "util/locale.h"
#include "fe/popupinfo.h"
#include "fe/fepopupconfirm.h"
#include "fe/festatenethelppopup.h"
#include "movie/mcoverlaymanager.h"
#include "ui/uistate.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "fe/fememcard.h"
#include "main/ssxapp.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/bxps2memcard.h"
#include "placementnew.h"
#include "util/menu.h"
#include "fe/debuglobbymenus.h"
#include "ui/uiicon.h"
#include "input/input.h"
#include "ealib/ustr.h"
#include "fe/ovstateeventresults.h"
#include "libc.h"

//100%
INCLUDE_ASM("fe/festatenethelppopup", __20cFEStateNetHelpPopupP9cUIEngineP8cUIState);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

struct sMcSlot9D48 {
    int v[2];
    sMcSlot9D48() {}
};

/**
 * Constructs a network help popup state owned by another state.
 *
 * Runs the cUIState constructor cUIState_cUIState1(engine, owner), stores cFEStateNetHelpPopup_vtbl, runs the empty
 * constructor of a 7-element array at +0x54 (8-byte elements), clears +0x4C and +0x50 (the flag that makes
 * cFEStateNetHelpPopup::handleEvent forward events to the owner), sets mHashName (+0xC) to 76 and clears the popup's
 * texts and options with cFEStateNetHelpPopup::clear().
 *
 * @param engine  the UI engine
 * @param owner   the parent state (mpParentState)
 */
cFEStateNetHelpPopup::cFEStateNetHelpPopup(cUIEngine* engine, cUIState* owner) : cUIState(engine, owner)
{
    new ((char*)&muiScreenName) sMcSlot9D48[7];
    miReleasedCount = 0;
    mbReferEventsToParent = 0;
    mHashName = 76;
    clear();
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", onCreateScreen__20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Creates the online help popup's screen ("help_popup") and plays its first frame.
 */
void cFEStateNetHelpPopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("help_popup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", handleEvent__20cFEStateNetHelpPopupiPv);
#ifdef SKIP_ASM
/**
 * Forwards an event to the state that opened the help popup.
 *
 * When +0x50 is non-zero and the parent state (mpParentState, +0x20) exists, returns the parent's virtual slot 24
 * (handleEvent) with @p msg and @p msgParam; otherwise returns 0.
 *
 * @param msg       the event id (On Tour: int msg)
 * @param msgParam  the event data (On Tour: void *pParam)
 * @return the parent's result, or 0
 */
int cFEStateNetHelpPopup::handleEvent(int msg, void* msgParam)
{
    if (mbReferEventsToParent != 0) {
        cUIState* obj = mpParentState;
        if (((void*)obj) != 0) {
            return obj->handleEvent(msg, msgParam);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", onUpdate__20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Closes the help popup once neither controller holds input 0x99, probably the help button that opened it.
 */
void cFEStateNetHelpPopup::onUpdate()
{
    int i;
    int found = 0;
    for (i = 0; i < 2; i++) {
        int** input = (int**)SSXApp->Inputs[i];
        int ok = *input != 0 && **input != 0;
        if (ok && ((cInput*)input)->getValue(153) != 0.0f) {
            found = 1;
        }
    }
    if (found == 0) {
        mpEngine->mStateStack.pop(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", onInputBegin__20cFEStateNetHelpPopupP8cUIInput);
#ifdef SKIP_ASM
/**
 * Consumes all controller input for the network help popup before its screens see it.
 *
 * The base UI update cUIState::onUpdate() skips the state's screens when this returns nonzero; onInputAlways still
 * runs.
 *
 * @return always true (input consumed)
 */
bool cFEStateNetHelpPopup::onInputBegin(cUIInput*)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", onWidgetCreate__20cFEStateNetHelpPopupP8cUIThing);
#ifdef SKIP_ASM
static inline int IsHash_1D9F38(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Binds the help popup's widgets by name: title, body and bottom note texts, the button icons and the seven
 * option rows.
 *
 * @param w  the widget being created
 */
void cFEStateNetHelpPopup::onWidgetCreate(cUIThing* w)
{
    int hashName = w->mHashName;
    if (hashName == GetHashValue32("OnlineAccSetup")) {
        mpScreenName = (cUIText*)w;
        w->mAttr.mWrap = true;
    } else if (hashName == GetHashValue32("TopText")) {
        mpDescription = (cUIText*)w;
        w->mAttr.mWrap = true;
    } else if (hashName == GetHashValue32("BottomNote")) {
        mpBottom = (cUIText*)w;
        w->mAttr.mWrap = true;
    } else if (IsHash_1D9F38(w->mHashName, "xselect")) {
        mpObject[0] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "ps2triangle")) {
        mpObject[1] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "ps2circle")) {
        mpObject[2] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "updownarrows")) {
        mpObject[3] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "leftrightarrows")) {
        mpObject[4] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "ps2l1")) {
        mpObject[6] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "ps2r1")) {
        mpObject[5] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "actrl")) {
        mpObject[8] = (cUIIcon*)w;
    } else if (IsHash_1D9F38(w->mHashName, "ps2sel")) {
        mpObject[7] = (cUIIcon*)w;
    } else {
        char buf[16];
        for (int i = 0; i < 7; i++) {
            sprintf(buf, "TextOption%d", i);
            if (hashName == GetHashValue32(buf)) {
                mpOptions[i] = (cUIText*)w;
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", createAndSetDescriptionString__20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");



/**
 * Builds the help popup's description: concatenates its (up to three) localised description strings and shows them in
 * the popup's text.
 *
 * Looks up each non-zero description id at +0x58 (stopping at the first 0) through SSXApp's FELocale (slot 4),
 * allocates one buffer of the total length (tag "cFEStateNetHelpPopup"), appends the strings with strcat1(),
 * hands it to cUIText::setUnicodeStringWrap() on the text at +0xAC and frees it again. With no description the text
 * gets a null string. cFEStateNetHelpPopup::onGainTransition() calls it.
 *
 */
void cFEStateNetHelpPopup::createAndSetDescriptionString()
{
    unsigned short* strs[3];
    unsigned short* buf = 0;
    int total = 0;
    int count = 0;
    int* ids = (int*)(&muiDescription[0]);
    int i = 0;
    do {
        if (ids[i] == 0) {
            break;
        }
        cFELocale* locale = SSXApp->FELocale;
        strs[i] = locale->getStringByHash(ids[i]);
        count++;
        total += USTR_length(strs[i]) + 1;
        i++;
    } while (i < 3);
    if (total > 0) {
        buf = new ("cFEStateNetHelpPopup", 0x100, 0) unsigned short[total];
        buf[0] = 0;
        for (int i = 0; i < count; i++) {
            strcat1(buf, strs[i]);
        }
    }
    mpDescription->setUnicodeStringWrap(buf);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenethelppopup", onGainTransition__20cFEStateNetHelpPopupb);
#ifdef SKIP_ASM
/**
 * Fills the help popup on its first transition: title, body, bottom note and one row per option with its
 * button icon.
 *
 * Rows past the option count are hidden; each shown row's icon is moved down 22 units per row. A missing
 * string
 * ID leaves the text empty; the body is built by createAndSetDescriptionString().
 *
 * @param bFirstTime  nonzero on the first transition
 * @return true
 */
bool cFEStateNetHelpPopup::onGainTransition(bool bFirstTime)
{
    if (bFirstTime) {
        if (muiScreenName) {
            mpScreenName->setUnicodeStringByID(muiScreenName);
        } else {
            mpScreenName->setAsciiString("");
        }
        if (muiDescription[0]) {
            createAndSetDescriptionString();
        } else {
            mpDescription->setAsciiString("");
        }
        if (muiBottomText) {
            mpBottom->setUnicodeStringByID(muiBottomText);
        } else {
            mpBottom->setAsciiString("");
        }
        for (int j = 0; j < 9; j++) {
            mpObject[j]->setVisible(0);
        }
        for (int i = 0; i < 7; i++) {
            if (i < miNumOptions) {
                mpOptions[i]->setVisible(1);
                mpObject[meObject[i]]->setVisible(1);
                t3Vector objectPos = mpObject[meObject[i]]->mPosition;
                objectPos.y += (float)i * 22.0f;
                mpObject[meObject[i]]->mPosition = objectPos;
                if (muiOptions[i]) {
                    mpOptions[i]->setUnicodeStringByID(muiOptions[i]);
                } else {
                    mpOptions[i]->setAsciiString("");
                }
            } else {
                mpOptions[i]->setVisible(0);
            }
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", onWidgetEvent__20cFEStateNetHelpPopupP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Closes the help popup on widget event kONPREV.
 *
 * @param pWidget  the widget, unused
 * @param msg  widget event number
 */
void cFEStateNetHelpPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (msg == cUIState::kONPREV) {
        mpEngine->mStateStack.pop(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", clear__20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Clears the help popup's contents: no options, no descriptions, every option's text 0 and icon -1.
 *
 * Sets the option count (+0x48, see cFEStateNetHelpPopup::setNumHelpOptions()), +0x54, the three description ids
 * (+0x58) and +0x64 to 0, and the seven option text ids (+0x68) to 0 and icons (+0x84) to -1 (see
 * cFEStateNetHelpPopup::setOption()). The help popup's constructor cFEStateNetHelpPopup::cFEStateNetHelpPopup() calls
 * it.
 */
void cFEStateNetHelpPopup::clear()
{
    cFEStateNetHelpPopup* helpPopup = this;
    int i;
    helpPopup->miNumOptions = 0;
    helpPopup->muiScreenName = 0;
    for (i = 2; i >= 0; i--) {
        helpPopup->muiDescription[i] = 0;
    }
    helpPopup->muiBottomText = 0;
    for (i = 0; i < 7; i++) {
        helpPopup->muiOptions[i] = 0;
        helpPopup->meObject[i] = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", setOption__20cFEStateNetHelpPopupiii);
#ifdef SKIP_ASM
/**
 * Sets option row @p optionNum of the help popup: its text id (table at +0x68) and its button icon (table at +0x84).
 *
 * @param optionNum  the row, 0-6
 * @param textId  the text id (hash of a "kT_HELP..." name)
 * @param iconIndex  the button icon to show next to it
 */
void cFEStateNetHelpPopup::setOption(int optionNum, int textId, int iconIndex)
{
    muiOptions[optionNum] = textId;
    meObject[optionNum] = iconIndex;
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", setNumHelpOptions__20cFEStateNetHelpPopupi);
#ifdef SKIP_ASM
/**
 * Sets how many option rows the help popup shows (+0x48).
 *
 * @param numOptions  the number of rows set with cFEStateNetHelpPopup::setOption (up to 7)
 */
void cFEStateNetHelpPopup::setNumHelpOptions(int numOptions)
{
    miNumOptions = numOptions;
}
#endif

//100%
INCLUDE_ASM("fe/festatenethelppopup", setDescription__20cFEStateNetHelpPopupii);
#ifdef SKIP_ASM
/**
 * Sets description line @p descriptionNum of the help popup (the text-id table at +0x58, three entries) to
 * @p description.
 *
 * Callers pass GetHashValue32 of a "kT_HELP..." text name; the popup stops at the first 0 entry when it builds its
 * text.
 *
 * @param descriptionNum  the line, 0-2
 * @param description  the text id (hash)
 */
void cFEStateNetHelpPopup::setDescription(int descriptionNum, int description)
{
    muiDescription[descriptionNum] = description;
}
#endif
