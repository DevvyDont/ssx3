#include "common.h"
#include "ui/uithing.h"
#include "be/beintoption.h"
#include "ui/uiengine.h"
#include "bx/bxstring.h"
#include "ui/uiscrollbar.h"
#include "ui/uitextscroll.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "fe/keyboardpopup.h"
#include "fe/ovstate.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "fe/hudradar.h"
#include "fe/ovstatetrophy.h"
#include "be/beintnetwork.h"
#include "fe/ovstateprofile.h"
#include "render/ps2graphicsman.h"
#include "online/gamecomm.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "ui/uistatestack.h"

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", onCreateScreen__23cOVState_PRIVATEMESSAGE);
#ifdef SKIP_ASM
/**
 * Builds the in-race private-message screen ("282ReadPrivateMessage") of the online chat overlay (overlay id 40).
 *
 * Shows "TextFromX" with the opponent's name (cBENetworkInterface_networkOpt.strOpponentName, as an ASCII string).
 * "AgreementSlider" becomes a vertical scroll bar (mAttr bit 0) with "ChatUpArrow", "ChatDownArrow" and
 * "slideroutline2" as its mpUpArrow, mpDownArrow and mpHideOnEmpty and meHideState 2. The chat scroller
 * "textScrollChat" gets bit 0 of mAttrTextScroll and input map 1 (cUITextScroll::setInputMap), is shown, gets the wrap
 * bit (mAttr 0x80), the colour (1, 0, 0, 0) through its virtual slot 11, mSelectedColour
 * cOVState_PRIVATEMESSAGE::chatSelectedColour and the scroll bar
 * as mpScrollBar. Ends with cOVState::onCreateScreen; returns early when the screen cannot be added. "AgreementSlider"
 * is used without a null check.
 */
void cOVState_PRIVATEMESSAGE::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("282ReadPrivateMessage"), 0);
    mpScreen = screen;
    if (screen == 0)
        return;
    screen->playFrame(0, 0);
    cUIText* fromText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextFromX"));
    if (fromText != 0)
    {
        fromText->setVisible(1);
        SSXApp->BE->getInterface(7);
        fromText->setAsciiString(cBENetworkInterface_networkOpt.strOpponentName);
    }
    cUIScrollBar* scrollBar = (cUIScrollBar*)mpScreen->getObjectByHashName(GetHashValue32("AgreementSlider"));
    scrollBar->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    void* upArrow = mpScreen->getObjectByHashName(GetHashValue32("ChatUpArrow"));
    void* downArrow = mpScreen->getObjectByHashName(GetHashValue32("ChatDownArrow"));
    void* sliderOutline = mpScreen->getObjectByHashName(GetHashValue32("slideroutline2"));
    scrollBar->mpUpArrow = (cUIThing*)upArrow;
    scrollBar->mpDownArrow = (cUIThing*)downArrow;
    scrollBar->mpHideOnEmpty = (cUIThing*)sliderOutline;
    scrollBar->meHideState = 2;
    cUITextScroll* chatScroll =
        (cUITextScroll*)mpScreen->getObjectByHashName(GetHashValue32("textScrollChat"));
    if (chatScroll != 0)
    {
        chatScroll->mAttrTextScroll.mMode = 1;
        chatScroll->setInputMap(1);
        chatScroll->setVisible(1);
        chatScroll->mAttr.mWrap = 1;
        chatScroll->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        chatScroll->mSelectedColour = cOVState_PRIVATEMESSAGE::chatSelectedColour;
        chatScroll->mpScrollBar = scrollBar;
    }
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", onGainTransition__23cOVState_PRIVATEMESSAGEb);
#ifdef SKIP_ASM
extern "C" int cGameComm_getQueuedChat(cGameComm* a, char* name, int len);

/**
 * Starts the chat overlay: on the first transition it shows a waiting incoming message, or else opens the keyboard.
 *
 * When @p bFirstTime is set it reads an incoming chat packet into mszMessage (cGameComm_getQueuedChat, up to 65
 * bytes) and appends it as the opponent's line (addChatLine); without one it opens the keyboard (openKeyboard with
 * empty texts and a 61-character limit).
 *
 * Likely bug: 65 bytes are allowed into mszMessage, which is 0x40 bytes; the 65th lands on the next word (unk_0DC,
 * where createKeyboard keeps its textObj).
 *
 * @param bFirstTime  nonzero on the first transition
 * @return true (the transition is done)
 */
bool cOVState_PRIVATEMESSAGE::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0) {
        char* message = mszMessage;
        if (cGameComm_getQueuedChat(cGameComm_mGameComm, message, 65) != 0) {
            addChatLine(message, 0);
        } else {
            openKeyboard(0, "", "", 0, 0, 61);
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", addChatLine__23cOVState_PRIVATEMESSAGEPci);
#ifdef SKIP_ASM
/**
 * Appends a chat line "<name>: <text>" to the chat overlay's scroller.
 *
 * Finds "textScrollChat" and does nothing without it. It saves the scroller's mLineSize, mSelectedIndex and
 * mLinesOffset, builds the line in a cBXString from our name (cBENetworkInterface_networkOpt.strMyName) when @p
 * ownMessage is set or the opponent's (cBENetworkInterface_networkOpt.strOpponentName) otherwise, ": " (str_colon_sp_b)
 * and @p text, adds it with cUITextScroll::addAsciiString, then trimAndRestoreTextScroll trims the scroller to 30 lines
 * and restores its scroll state from the saved values.
 *
 * @param text  the message text
 * @param ownMessage  nonzero for our own message, 0 for the opponent's
 */
void cOVState_PRIVATEMESSAGE::addChatLine(char* text, int ownMessage)
{
    cUITextScroll* obj = (cUITextScroll*)((char*)mpScreen->getObjectByHashName(GetHashValue32("textScrollChat")));
    if (((char*)obj) == 0) {
        return;
    }
    unsigned short lineCount = obj->mLineSize;
    unsigned short selectedIndex = obj->mSelectedIndex;
    unsigned short linesOffset = obj->mLinesOffset;
    SSXApp->BE->getInterface(7);
    if (ownMessage != 0) {
        cBXString lineText(cBENetworkInterface_networkOpt.strMyName);
        lineText.Concat(": ");
        lineText.Concat(text);
        obj->addAsciiString(lineText.Str);
    } else {
        cBXString lineText(cBENetworkInterface_networkOpt.strOpponentName);
        lineText.Concat(": ");
        lineText.Concat(text);
        obj->addAsciiString(lineText.Str);
    }
    trimAndRestoreTextScroll(obj, 0x1E, 8, lineCount, selectedIndex, linesOffset, 0, 1);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", onUpdate__23cOVState_PRIVATEMESSAGE);
#ifdef SKIP_ASM
/**
 * Updates the chat overlay each frame: closes it when the online pause runs out and shows incoming messages.
 *
 * After cOVState::onUpdate, if cGameComm_mGameComm exists and its mPauseTimeout or mOverlayTimeout has reached 0, it
 * closes the engine's popups (cUIStateStack_popToState on the state stack) and sets this state's mAttrState to mode 7 with
 * mPendingDelete. While the screen exists it then reads an incoming chat packet into mszMessage
 * (cGameComm_getQueuedChat, up to 65 bytes) and appends it as the opponent's line (addChatLine).
 */
void cOVState_PRIVATEMESSAGE::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        int ok = gameComm->mPauseTimeout == 0 || gameComm->mOverlayTimeout == 0;
        if (ok) {
            cUIStateStack_popToState(&mpEngine->mStateStack);
            mAttrState = (mAttrState & ~0x3F00) | 0x780;
        }
    }
    if (mpScreen != 0) {
        char* message = mszMessage;
        if (cGameComm_getQueuedChat(cGameComm_mGameComm, message, 65) != 0) {
            addChatLine(message, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", onPopupEvent__23cOVState_PRIVATEMESSAGEP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Forgets the chat overlay's keyboard popup (mpKeyboard) when that popup reports kONPOPUPDESTROY.
 *
 * @param pPopup  the popup that sent the event
 * @param Event  the event id; only kONPOPUPDESTROY is handled
 */
void cOVState_PRIVATEMESSAGE::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (Event == cUIState::kONPOPUPDESTROY) {
        if (pPopup == mpKeyboard) {
            mpKeyboard = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", onWidgetEvent__23cOVState_PRIVATEMESSAGEP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the chat overlay's widget events: closing it, opening the keyboard and sending the typed message.
 *
 * Ignored without a screen. kONPREV, while no keyboard is open, pops the top state (cUIStateStack::pop on the engine's
 * stack) and sets this state's mAttrState to mode 7 with mPendingDelete. kONNEXT, while no keyboard is open, opens the
 * keyboard (openKeyboard, empty texts, 61 characters) and calls setIncludeKey(75, 1, 2) on it. kONKEYBOARDEND first
 * shows any incoming message (cGameComm_getQueuedChat, addChatLine), then sends the keyboard's mszEditString when it
 * is not empty (cGameComm::sendChat on cGameComm_mGameComm) and appends it as our own line. Other events go to
 * cOVState::onWidgetEvent. kONKEYBOARDEND reads mpKeyboard without checking that one is open.
 *
 * @param pWidget  the widget (passed on to cOVState::onWidgetEvent)
 * @param Event  the event id
 */
void cOVState_PRIVATEMESSAGE::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (mpScreen == 0) {
        return;
    }
    switch (Event) {
    case cUIState::kONPREV:
        if (mpKeyboard == 0) {
            mpEngine->mStateStack.pop(1);
            mAttrState = (mAttrState & ~0x3F00) | 0x780;
        }
        break;
    case cUIState::kONNEXT:
        if (mpKeyboard == 0) {
            openKeyboard(0, "", "", 0, 0, 61);
            mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        }
        break;
    case cUIState::kONKEYBOARDEND: {
        char* message = mszMessage;
        if (cGameComm_getQueuedChat(cGameComm_mGameComm, message, 65) != 0) {
            addChatLine(message, 0);
        }
        char* typedText = mpKeyboard->mszEditString;
        if ((int)strlen(typedText) != 0) {
            cGameComm_mGameComm->sendChat(typedText);
            addChatLine(typedText, 1);
        }
        break;
    }
    default:
        cOVState::onWidgetEvent(pWidget, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", openKeyboard__23cOVState_PRIVATEMESSAGEiPcT2iii);
#ifdef SKIP_ASM
/**
 * Opens the chat overlay's keyboard with a prompt and a starting text.
 *
 * createKeyboard creates and pushes the keyboard popup (mpKeyboard), setStatic2 sets its static (prompt) text to
 * @p staticText and setInputText its edit text to @p inputText.
 *
 * @param textObj  stored in unk_0DC by createKeyboard (the callers pass 0)
 * @param staticText  the prompt text (a char*)
 * @param inputText  the initial edit text (a char*)
 * @param password  nonzero for a password keyboard
 * @param miscData  the popup's miMiscData
 * @param maxChars  the text length limit
 */
void cOVState_PRIVATEMESSAGE::openKeyboard(int textObj, char* staticText, char* inputText, int password, int miscData,
                                           int maxChars)
{
    createKeyboard(textObj, password, miscData, maxChars);
    mpKeyboard->setStatic2(staticText);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprivatemessage", createKeyboard__23cOVState_PRIVATEMESSAGEiiii);
#ifdef SKIP_ASM
/**
 * Creates the chat overlay's keyboard popup and pushes it on the UI state stack.
 *
 * Allocates a 1092-byte cKeyboardPopup ("cKeyboardPopup", flags 0x100), constructs it for this state's engine with this
 * state as owner, @p password and controller bits 0xF, stores it in mpKeyboard and pushes it with
 * cUIStateStack::pushPopup on the state stack of the screen's engine (mpScreen->mpState->mpEngine). Then it sets the
 * popup's miMiscData to @p miscData, setMaxCharacters(@p maxChars), meType 0, includes key 75 and keys 0..13
 * (setIncludeKey, setIncludeQuickKeyRow), sets mbCallParentsUpdate and stores @p textObj in unk_0DC.
 *
 * @param textObj  stored in unk_0DC (the callers pass 0)
 * @param password  nonzero for a password keyboard
 * @param miscData  the popup's miMiscData
 * @param maxChars  the text length limit
 */
void cOVState_PRIVATEMESSAGE::createKeyboard(int textObj, int password, int miscData, int maxChars)
{
    void* keyboard = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, password, 0xF);
    mpKeyboard = (cKeyboardPopup*)keyboard;
    mpScreen->mpState->mpEngine->mStateStack.pushPopup((cUIState*)keyboard);
    mpKeyboard->miMiscData = miscData;
    mpKeyboard->setMaxCharacters(maxChars);
    mpKeyboard->meType = 0;
    mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
    mpKeyboard->setIncludeQuickKeyRow(true);
    mpKeyboard->mbCallParentsUpdate = 1;
    // unk_0DC has no evidence-backed name; it stays an offset store
    *(int*)((char*)this + 0xDC) = textObj;
}
#endif
