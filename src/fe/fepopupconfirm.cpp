#include "common.h"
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
#include "bx/memory.h"
#include "util/bxps2memcard.h"

#ifdef SKIP_ASM
extern "C" void* strcpy1(void* dst, void* src);
#endif

//100%
INCLUDE_ASM("fe/fepopupconfirm", __15cFEPopupConfirmP9cUIEngineP8cUIStatePviiiii);
#ifdef SKIP_ASM
extern "C" void initPopup__15cFEPopupConfirmPUsiiiii(cFEPopupConfirm* self, void* a1, int a2, int a3, int a4, int a5, int a6);

/**
 * Constructs a confirmation popup: builds the cScreenPopup base, picks its background, then runs initPopup().
 *
 * The background (info.meBackgroundType, +0x17C) is 1 (blue) while cFEPopupConfirm::mUsePreFE is 0
 * (cSSXApp::startFELoad clears it, so probably in the front end), else 2 (black) with layer offset 4
 * (info.miLayerOffset, +0x14C), which initPopup() then overwrites with @p layerOffset.
 *
 * @param engine  the UI engine (On Tour pEngine)
 * @param owner  the parent state (On Tour pParentState)
 * @param ustrDisplay  the message, a 16-bit string
 * @param bYesOnly  nonzero for a single button
 * @param bNoButtons  nonzero for no buttons
 * @param layerOffset  draw-layer offset of the popup
 * @param passUpdate  nonzero to keep updating the parent state while the popup is up
 * @param bSnowFlake  passed on to initPopup(), which ignores it
 */
cFEPopupConfirm::cFEPopupConfirm(cUIEngine* engine, cUIState* owner, void* ustrDisplay, int bYesOnly, int bNoButtons,
        int layerOffset, int passUpdate, int bSnowFlake)
    : cScreenPopup(engine, owner)
{
    if (cFEPopupConfirm::mUsePreFE == 0) {
        info.meBackgroundType = 1;
    } else {
        info.meBackgroundType = 2;
        info.miLayerOffset = 4;
    }
    cFEPopupConfirm::initPopup((unsigned short*)ustrDisplay, bYesOnly, bNoButtons, layerOffset, passUpdate, bSnowFlake);
}
#endif

//100%
INCLUDE_ASM("fe/fepopupconfirm", initPopup__15cFEPopupConfirmPUsiiiii);
#ifdef SKIP_ASM
/**
 * Sets up a confirmation popup's info: Yes/No options, message, button count and layer, then redraws it.
 *
 * Names options 0 and 1 "kT_CMNYes" and "kT_CMNNo" (popup type 2), sets the default option to 0, clears the
 * pass-update and receive-previous flags, copies the message to +0x360 and points info.mtMessage at the copy.
 * No buttons: type 0, button count (+0xBF8) 0, pass-update on; yes only: type 1, count 1; otherwise count 2.
 * Redraws when the popup has a screen (+0x40).
 *
 * The message is copied twice; a null @p ustrDisplay converts "" into the buffer and then still copies from
 * the null pointer.
 *
 * @param ustrDisplay  the message, a 16-bit string
 * @param bYesOnly  nonzero for a single button
 * @param bNoButtons  nonzero for no buttons (wins over @p bYesOnly)
 * @param layerOffset  draw-layer offset, stored in info.miLayerOffset
 * @param passUpdate  stored in info.mbPassUpdate for the one- and two-button kinds
 * @param bSnowFlake  unused
 */
// PORT: a6 is unused
void cFEPopupConfirm::initPopup(unsigned short* ustrDisplay, int bYesOnly, int bNoButtons, int layerOffset,
                                int passUpdate, int bSnowFlake)
{
    void* str = ustrDisplay;
    cPopupInfo* sub = &info;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
    sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
    info.meType = 2;
    info.miLayerOffset = layerOffset;
    info.miDefaultOption = 0;
    info.mbPassUpdate = 0;
    info.mbReceivePrev = 0;
    char* displayText;
    if (str) {
        strcpy1(&mDisplayText[0], str);
        displayText = (char*)&mDisplayText[0];
    } else {
        displayText = (char*)&mDisplayText[0];
        strcpy3((unsigned short*)displayText, "");
    }
    strcpy1(displayText, str);
    if (bNoButtons) {
        mNumButtons = 0;
        sub->mbPassUpdate = 1;
        sub->meType = 0;
    } else if (bYesOnly) {
        mNumButtons = 1;
        sub->meType = 1;
        sub->mbPassUpdate = passUpdate;
    } else {
        mNumButtons = 2;
        sub->mbPassUpdate = passUpdate;
    }
    sub->mtMessage.pustr = (const unsigned short*)displayText;
    sub->mtMessage.eType = 1;
    if ((int)mpScreen) {
        redrawPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopupconfirm", setButtonText__15cFEPopupConfirmPUsUi);
#ifdef SKIP_ASM
void cPopupInfo_setPopupOptionNames1(void* slots, int idx, int data) __asm__("setPopupOptionNames1__10cPopupInfoiPCUs");

/**
 * Sets the label of one of a confirmation popup's buttons, then redraws the popup if it has a screen.
 *
 * Button 0 copies the text to +0x9A0 and button 1 (only when the popup has two or more buttons, +0xBF8) to
 * +0xA68; any other value makes it a three-button popup (type and count 3) and copies to +0xB30. The copy
 * becomes that option's name (setPopupOptionNames).
 *
 * @param src  the label, a 16-bit string (On Tour ustrText)
 * @param mode  which button: 0, 1, or anything else for a third one (On Tour uiButton)
 */
void cFEPopupConfirm::setButtonText(unsigned short*src, unsigned int mode)
{
    void* slots = (char*)&info;
    if (mode == 0) {
        void* buttonText = (char*)&mYesText[0];
        strcpy1(buttonText, src);
        cPopupInfo_setPopupOptionNames1(slots, 0, (int)buttonText); // PORT: pointer passed as int
    } else if (mode == 1) {
        if (mNumButtons >= 2) {
            void* buttonText = (char*)&mNoText[0];
            strcpy1(buttonText, src);
            cPopupInfo_setPopupOptionNames1(slots, 1, (int)buttonText);
        }
    } else {
        void* buttonText = (char*)&mAltText[0];
        mNumButtons = 3;
        info.meType = 3;
        strcpy1(buttonText, src);
        cPopupInfo_setPopupOptionNames1(slots, 2, (int)buttonText);
    }
    if ((int)mpScreen != 0) {
        redrawPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopupconfirm", setMessage__15cFEPopupConfirmPUs);
#ifdef SKIP_ASM
/**
 * Sets the confirm popup's message text, redrawing the popup when it is already up.
 *
 * Copies the 16-bit string into the popup's own buffer (+0x360, On Tour mDisplayText), points the popup info's
 * text (+0xC4) at it and sets +0xC0 to 1; when +0x40 is set, calls cScreenPopup::redrawPopup(). A null or empty
 * string changes nothing.
 *
 * @param src  the new 16-bit message
 */
void cFEPopupConfirm::setMessage(unsigned short*src)
{
    if (src != 0 && strlen1(src) != 0) {
        void* dst = (char*)&mDisplayText[0];
        strcpy1(dst, src);
        info.mtMessage.pustr = (const unsigned short*)dst;
        info.mtMessage.eType = 1;
        if ((int)mpScreen != 0) {
            redrawPopup();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopupconfirm", setDefaultButton__15cFEPopupConfirmUi);
#ifdef SKIP_ASM
extern "C" void redrawPopup__12cScreenPopup(void*, int);

/**
 * Sets a confirmation popup's default button, then redraws the popup if it has a screen.
 *
 * Stores @p uiButton in the popup info's miDefaultOption (+0x168). The redraw is declared with a second
 * argument that cScreenPopup::redrawPopup does not take.
 *
 * @param uiButton  index of the default button
 */
void cFEPopupConfirm::setDefaultButton(unsigned int uiButton)
{
    info.miDefaultOption = uiButton;
    if ((int)mpScreen != 0) {
        redrawPopup__12cScreenPopup(this, uiButton);
    }
}
#endif
