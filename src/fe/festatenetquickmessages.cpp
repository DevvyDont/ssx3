#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "render/2drender.h"
#include "bx/bxstring.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "render/font.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uiscrollbar.h"
#include "util/menu.h"
#include "ui/uithing.h"
#include "fe/festatenethelppopup.h"
#include "ui/uimenu.h"
#include "fe/screenpopup.h"
#include "fe/keyboardpopup.h"
#include "be/beintnewrace.h"
#include "ui/uitext.h"
#include "fe/festatelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festateonlineagreement.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatechatroom.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/popupinfo.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/ustr.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
struct cBXString;
struct cUIScreen;
extern "C" void* __24cFEStateNetQuickMessagesP9cUIEngine(cFEStateNetQuickMessages* self, cUIEngine* a1);
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", __24cFEStateNetQuickMessagesP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the quick-messages editor state: cFEStateNet constructor with no parent, mHashName 0x4B, its vtable.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateNetQuickMessages::cFEStateNetQuickMessages(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 75;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onCreateScreen__24cFEStateNetQuickMessages);
#ifdef SKIP_ASM
/**
 * Creates and plays the "206QuickMessages" screen and clears mbChanged.
 */
void cFEStateNetQuickMessages::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("206QuickMessages"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mbChanged = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onUpdate__24cFEStateNetQuickMessages);
#ifdef SKIP_ASM
/**
 * Updates the quick-messages editor: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateNetQuickMessages::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", fillHelpPopup__24cFEStateNetQuickMessagesP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the quick-messages screen (cFEStateNetQuickMessages's vtable slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP206QuickMessages" (popup + 0x54), the description
 * "kT_HELP206QuickMessagesMessage" and the options "kT_HELPCmnChangeHighlight" (icon 3), "kT_HELP206EnterMessage" (0),
 * "kT_HELPCmnPrevious" (1) and "kT_206ResetMessages" (7) via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetQuickMessages::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP206QuickMessages");
    popup->setDescription(0, GetHashValue32("kT_HELP206QuickMessagesMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELP206EnterMessage"), 0);
    popup->setOption(2, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(3, GetHashValue32("kT_206ResetMessages"), 7);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onWidgetCreate__24cFEStateNetQuickMessagesP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash1C2298(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the quick-messages widgets as the screen creates them.
 *
 * "username" gets the placeholder " " (str_sp) and is made visible; "Menu" gets attribute bit 0; each of
 * "message00".."message09" gets " ", is made visible, gets id i and is kept in mpMessage[i].
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateNetQuickMessages::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    char buf[32];
    if (IsHash1C2298(text->mHashName, "username")) {
        text->setAsciiString(" ");
        text->setVisible(1);
    } else if (IsHash1C2298(text->mHashName, "Menu")) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    } else {
        int i;
        for (i = 0; i < 10; i++) {
            sprintf(buf, "message%02d", i);
            if (IsHash1C2298(text->mHashName, buf)) {
                text->setAsciiString(" ");
                text->setVisible(1);
                text->mMiscData = i;
                mpMessage[i] = text;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onGainTransition__24cFEStateNetQuickMessagesb);
#ifdef SKIP_ASM
extern "C" void showAllMessageRows__24cFEStateNetQuickMessages(cFEStateNetQuickMessages* self);

/**
 * Prepares the quick-messages editor as it opens: calls its slot 32 and, the first time, fills the messages.
 *
 * The fill is cFEStateNetQuickMessages::showAllMessageRows.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateNetQuickMessages::onGainTransition(bool bFirstTime)
{
    publishPresence();
    if (bFirstTime != 0) {
        this->showAllMessageRows();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", showAllMessageRows__24cFEStateNetQuickMessages);
#ifdef SKIP_ASM
extern "C" void showMessageRow__24cFEStateNetQuickMessagesi(cFEStateNetQuickMessages* self, int i);

/**
 * Refreshes all ten quick-message rows: cFEStateNetQuickMessages::showMessageRow for 0..9.
 */
void cFEStateNetQuickMessages::showAllMessageRows()
{
    int i;
    for (i = 0; i < 10; i++) {
        this->showMessageRow(i);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", showMessageRow__24cFEStateNetQuickMessagesi);
#ifdef SKIP_ASM
extern "C" void setFittedText__24cFEStateNetQuickMessagesP7cUITextPc(cFEStateNetQuickMessages* self, cUIText* text, char* str);



/**
 * Writes quick message @p idx into its row as "Q<idx+1>" followed by the message.
 *
 * Builds a cBXString from "Q%d" with idx + 1 and appends the player's custom message from the option interface
 * (cBE_getInterface kind 4, cBEOptionInterface::getQuickKeyMessage) or, when that slot is empty, the localised default
 * (cBEOptionInterface::getDefaultQuickKeyMessageHashValue looked up through SSXApp->FELocale's slot 4, copied with
 * USTR_strcpyW). The result goes to mpMessage[idx] through cFEStateNetQuickMessages::setFittedText.
 *
 * @param idx  the message index, 0..9
 */
void cFEStateNetQuickMessages::showMessageRow(int idx)
{
    char buf[16];
    cBEOptionInterface* iface = (cBEOptionInterface*)cBE::getBE()->getInterface(4);
    sprintf(buf, "Q%d: ", idx + 1);
    cBXString label(buf);
    char* msg = iface->getQuickKeyMessage(idx);
    if (msg == 0) {
        char wideText[0x40];
        cFELocale* locale = SSXApp->FELocale;
        void* str = locale->getStringByHash(iface->getDefaultQuickKeyMessageHashValue(idx));
        USTR_strcpyW(wideText, (unsigned short*)str);
        label.Concat(wideText);
    } else {
        label.Concat(msg);
    }
    setFittedText((cUIText*)((void*)mpMessage[idx]), label.Str);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", setFittedText__24cFEStateNetQuickMessagesP7cUITextPc);
#ifdef SKIP_ASM
struct cUIText;



static inline void Measure1C2578(cUIText* text, const char* s, tRect* out)
{
    cFont* f = (cFont*)text->getFont();
    f->textExtent(s, out, 0, f->Scale.x, f->Scale.y);
}

/**
 * Sets a text widget's ascii string, shortening it with an ellipsis when it does not fit.
 *
 * Takes the widget's bounds from its virtual slot 20, scales its font's current size (font + 0x38/0x3C) by the widget's
 * scale (+0x50), copies @p str into an 80-byte buffer and, while the measured width (cFont_textExtent) exceeds the
 * available width minus the width of str_dot_dot_dot (the ellipsis), drops the last character. A shortened string gets
 * str_dot_dot_dot appended; an unshortened one is set unchanged (cUIText::setAsciiString). The buffer copy has no
 * length check.
 *
 * @param vtext  the cUIText to set
 * @param str  the text to show
 */
void cFEStateNetQuickMessages::setFittedText(cUIText* vtext, char* str)
{
    cUIText* text = (cUIText*)vtext;
    int cut = 0;
    t3Vector scale = *(&text->mScale);
    tRect box;
    ((cUIThing*)text)->getSize((t3Vector*)&box);
    cFont* font = (cFont*)text->getFont();
    float sx = scale.x;
    float sy = scale.y;
    font->Scale.x = font->BaseScale.x * sx;
    font->Scale.y = font->BaseScale.y * sy;
    int i = (int)strlen(str) - 1;
    char buf[80];
    strcpy(buf, str);
    const char* ell = "...";
    tRect sz;
    tRect dots;
    Measure1C2578(text, ell, &dots);
    Measure1C2578(text, buf, &sz);
    while (box.X - dots.W < sz.W) {
        cut = 1;
        buf[i--] = 0;
        Measure1C2578(text, buf, &sz);
    }
    if (cut) {
        strcat(buf, ell);
        text->setAsciiString(buf);
    } else {
        text->setAsciiString(str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onWidgetEvent__24cFEStateNetQuickMessagesP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void handleKeyboardText__24cFEStateNetQuickMessages(cFEStateNetQuickMessages* self);

/**
 * Handles the quick-messages editor: edit a message, reset them all, save on back.
 *
 * kONNEXT on message row i (< 10) opens the keyboard titled "kT_POPUP206EditQuickMessage" (keyboard id i, 63
 * characters, key 0x4B included) with the player's message i (cBEOptionInterface::getQuickKeyMessage on the option interface) or, when unset,
 * its localised default. kONPREV asks "kT_POPUP206SaveQuickMessage" (yes / no, default yes, id 0x83A) when mbChanged
 * is set, else switches back to a new cFEStateNetSSXWorld. kONSELECT asks "kT_POPUP206CheckResetMessages" (yes / no,
 * default no, id 0x83B). kONMISC calls cFEStateNet::openMessenger unless mAttrState bits 1-2 are set; kONKEYBOARDEND (keyboard done)
 * stores the edit (cFEStateNetQuickMessages::handleKeyboardText); the rest go to the cFEStateNet handler.
 *
 * @param w  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetQuickMessages::onWidgetEvent(cUIThing* w, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT: {
        unsigned int idx = w->mMiscData;
        if (idx < 10) {
            cBEOptionInterface* iface = (cBEOptionInterface*)cBE::getBE()->getInterface(4);
            char* name = iface->getQuickKeyMessage(idx);
            if (name == 0) {
                char msgBuf[0x40];
                cFELocale* locale = SSXApp->FELocale;
                void* str = locale->getStringByHash(iface->getDefaultQuickKeyMessageHashValue(idx));
                USTR_strcpyW(msgBuf, (unsigned short*)str);
                this->openKeyboardWithLabelID(0, GetHashValue32("kT_POPUP206EditQuickMessage"), msgBuf, 0, idx, 0x3F);
            } else {
                this->openKeyboardWithLabelID(0, GetHashValue32("kT_POPUP206EditQuickMessage"), name, 0, idx, 0x3F);
            }
            mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        }
        break;
    }
    case cUIState::kONPREV:
        if (mbChanged != 0) {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 2;
            cPopupInfo* sub = &popup->info;
            int hash = GetHashValue32("kT_POPUP206SaveQuickMessage");
            popup->info.mtMessage.eType = 3;
            popup->info.mtMessage.ui = hash;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            popup->info.miDefaultOption = 0;
            popup->info.miMiscData = 2106;
            this->showPopup(popup);
        } else {
            pushState(new ("cFEStateNetSSXWorld", 0, 0) cFEStateNetSSXWorld(mpEngine));
        }
        break;
    case cUIState::kONMISC:
        if (!(mAttrState & 6)) {
            this->openMessenger();
        }
        break;
    case cUIState::kONKEYBOARDEND:
        this->handleKeyboardText();
        break;
    case cUIState::kONSELECT: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        int hash = GetHashValue32("kT_POPUP206CheckResetMessages");
        popup->info.mtMessage.eType = 3;
        popup->info.mtMessage.ui = hash;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.miMiscData = 2107;
        popup->info.miDefaultOption = 1;
        this->showPopup(popup);
        break;
    }
    default:
        cFEStateNet::onWidgetEvent(w, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", handleKeyboardText__24cFEStateNetQuickMessages);
#ifdef SKIP_ASM
/**
 * Stores the quick message the player just typed into the slot being edited.
 *
 * The slot is the keyboard popup's miMiscData (mpKeyboard + 0x18); slots 10 and up are ignored. An empty entry shows
 * "kT_POPUP206EmptyMessages" with one "kT_BTNOK" option (miMiscData 0x83C) and calls cBEOptionInterface::resetQuickKey
 * on the slot; otherwise the typed text (mpKeyboard + 0x74) is copied into the 64-byte slot
 * cBEOptionInterface::mOption.szQuickMessage[idx] with strcpy. Either way it sets mbChanged, calls the option
 * interface's (cBE_getInterface kind 4) virtual slot 1 through its vtable at +0xC and redraws the row
 * (cFEStateNetQuickMessages::showMessageRow).
 */
void cFEStateNetQuickMessages::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    unsigned int idx = (unsigned int)keyboard->miMiscData;
    char* name = keyboard->mszEditString;
    if (idx < 10) {
        cBEOptionInterface* iface = (cBEOptionInterface*)((char*)cBE::getBE()->getInterface(4));
        if (strlen(name) == 0) {
            cScreenPopup* pop = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &pop->info;
            pop->info.meType = 1;
            pop->info.mtMessage.ui = GetHashValue32("kT_POPUP206EmptyMessages");
            pop->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            pop->info.miMiscData = 2108;
            this->showPopup((cScreenPopup*)pop);
            iface->resetQuickKey(idx);
        } else {
            char* src = mpKeyboard->mszEditString;
            strcpy(cBEOptionInterface::mOption.szQuickMessage[idx], src);
        }
        mbChanged = 1;
        iface->submit();
        this->showMessageRow(idx);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onPopupEvent__24cFEStateNetQuickMessagesP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void onSaveChangesPopupEvent__24cFEStateNetQuickMessagesP8cUIStatei(cFEStateNetQuickMessages* self, cUIState* a1, int a2);
extern "C" void onResetMessagesPopupEvent__24cFEStateNetQuickMessagesP8cUIStatei(cFEStateNetQuickMessages* self, cUIState* a1, int a2);

/**
 * Hands a popup's event in the quick-messages editor to the handler for that popup's id.
 *
 * 0x83A (save) cFEStateNetQuickMessages::onSaveChangesPopupEvent, 0x83B (reset) cFEStateNetQuickMessages::onResetMessagesPopupEvent, any other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateNetQuickMessages::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2106:
        this->onSaveChangesPopupEvent(pPopup, Event);
        break;
    case 2107:
        this->onResetMessagesPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickmessages", onResetMessagesPopupEvent__24cFEStateNetQuickMessagesP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Popup handler for the quick-messages screen's 0x83B (reset messages) popup: yes restores the default messages.
 *
 * On kONSCREENPOPUPOPTION0 it restores the defaults in the option interface (cBEOptionInterface::resetAllQuickKeys on
 * cBE_getInterface kind 4), sets mbChanged, calls the interface's virtual slot 1, redraws all rows (cFEStateNetQuickMessages::showAllMessageRows) and
 * then runs cFEStateNet::onPopupEvent. Other events only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateNetQuickMessages::onResetMessagesPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cBEOptionInterface* iface = (cBEOptionInterface*)cBE::getBE()->getInterface(4);
        iface->resetAllQuickKeys();
        mbChanged = 1;
        iface->submit();
        showAllMessageRows();
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetquickmessages", onSaveChangesPopupEvent__24cFEStateNetQuickMessagesP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Popup handler for the quick-messages screen's 0x83A (save changes?) popup: yes goes to the save screen, no back to
 * SSX World.
 *
 * kONSCREENPOPUPOPTION0 runs cFEStateNet::onPopupEvent and switches to a new cFEStateOptionsDeviceSelect (cMemMan_alloc
 * 0x23C, cFEStateOptionsDeviceSelect::cFEStateOptionsDeviceSelect with 2, 1, 1); kONSCREENPOPUPOPTION1 runs
 * cFEStateNet::onPopupEvent and switches to a new cFEStateNetSSXWorld (0x6D0). Both switches go through cFEStateNet::pushState.
 * Other events only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateNetQuickMessages::onSaveChangesPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        pushState(new ("cFEStateOptionsDeviceSelect", 0, 0)
            cFEStateOptionsDeviceSelect(mpEngine, 2, 1, 1));
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION1);
        pushState(new ("cFEStateNetSSXWorld", 0, 0) cFEStateNetSSXWorld(mpEngine));
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif
