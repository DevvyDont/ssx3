#include "common.h"
#include "ui/uiengine.h"
#include "ui/uimenu.h"
#include "fe/festate.h"
#include "fe/festateload.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "fe/festatecredits.h"
#include "render/ps2graphicsman.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"

#ifdef SKIP_ASM
extern "C" void onGainFocus__8cFEStateP8cUIState(cFEState* self, cUIState* a1);
#endif

//100%
INCLUDE_ASM("fe/festatestore", onGainFocus__8cFEStateP8cUIState);
#ifdef SKIP_ASM
extern "C" signed char getValue__12cFEFlowStatec(void* self, char a1);
// NOTE: placeholder for the object at $gp+0x1D90 (no symbol in the target)
struct sFlowState_865A8 {
    signed char count;
    char* states;
};
extern sFlowState_865A8 gFlowState;

/**
 * Gives an FE state focus and restores the selection of its first screen's "Menu" from the FE flow state.
 *
 * The index saved for the state's id (mHashName, 0xC) is read from the flow state (gFlowState, cFEFlowState::getValue)
 * and set with cUIMenu::setSelectedByIndex(); then cUIState::onGainFocus() runs.
 *
 * @param pPrevState  the state that had focus before, passed on to cUIState::onGainFocus()
 */
void cFEState::onGainFocus(cUIState* pPrevState)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    if (screen != 0) {
        cUIMenu* menu = (cUIMenu*)screen->getObjectByHashName(GetHashValue32("Menu"));
        if (menu != 0) {
            menu->setSelectedByIndex(getValue__12cFEFlowStatec(&gFlowState, *(signed char*)&mHashName));
        }
    }
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festatestore", onLoseFocus__8cFEStateP8cUIState);
#ifdef SKIP_ASM
extern "C" void setValue__12cFEFlowStatecc(void* self, char a1, char a2);
// NOTE: placeholder for the object at $gp+0x1D90 (no symbol in the target)

/**
 * Front-end state losing focus: remembers which menu entry was selected, so it can be restored later.
 *
 * Finds the "Menu" object on the state's first screen and calls cFEFlowState::setValue (On Tour cFEFlowState::setValue)
 * on the flow state gFlowState with this state's id (+0xC) and the menu's selected index (+0x95).
 */
void cFEState::onLoseFocus(cUIState*)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    if (screen != 0) {
        cUIMenu* obj = (cUIMenu*)screen->getObjectByHashName(GetHashValue32("Menu"));
        if (((void*)obj) != 0) {
            setValue__12cFEFlowStatecc(&gFlowState, *(signed char*)&mHashName, (signed char)obj->mScrollItemCurrent);
        }
    }
}
#endif
